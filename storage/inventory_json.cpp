#include "inventory_json.h"
#include "custom_period_item.h"
#include "homemade_cooked_item.h"
#include "opened_packaged_item.h"
#include "periodic_reminder_item.h"
#include "sealed_packaged_item.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <stdexcept>

namespace {
using Object = QJsonObject;
using Array = QJsonArray;

[[noreturn]] void invalid(const QString& reason)
{
    throw std::runtime_error(reason.toStdString());
}

QString text(const Object& obj, const QString& key)
{
    const auto value = obj.value(key).toString();
    if (value.trimmed().isEmpty())
        invalid(key + " 必须为非空字符串");
    return value;
}

int number(const Object& obj, const QString& key)
{
    const int value = obj.value(key).toInt(-1);
    if (value < 0)
        invalid(key + " 必须为非负整数");
    return value;
}

Array array(const Object& obj, const QString& key)
{
    if (!obj.value(key).isArray())
        invalid(key + " 必须是数组");
    return obj.value(key).toArray();
}

QStringList strings(const Object& obj, const QString& key)
{
    QStringList list;
    for (const auto& value : array(obj, key)) {
        if (value.toString().trimmed().isEmpty())
            invalid(key + " 含无效字符串");
        if (!list.contains(value.toString()))
            list.append(value.toString());
    }
    return list;
}

QDate date(const Object& obj, const QString& key)
{
    const auto value = text(obj, key);
    auto result = QDate::fromString(value, Qt::ISODate);
    if (!result.isValid() || result.toString(Qt::ISODate) != value)
        invalid(key + " 应为有效日期 YYYY-MM-DD");
    return result;
}

Object writePackage(const PackageExpiry& expiry)
{
    Object obj;
    if (auto production = expiry.productionDate())
        obj["productionDate"] = production->toString(Qt::ISODate);
    if (auto life = std::get_if<ShelfLife>(&expiry.source())) {
        obj["source"] = "duration";
        obj["shelfLifeValue"] = life->value;
        switch (life->unit) {
        case ShelfLifeUnit::Day: obj["shelfLifeUnit"] = "day"; break;
        case ShelfLifeUnit::Month: obj["shelfLifeUnit"] = "month"; break;
        case ShelfLifeUnit::Year: obj["shelfLifeUnit"] = "year"; break;
        }
    } else {
        obj["source"] = "printedDate";
        obj["packageDueDate"] = expiry.dueDate().toString(Qt::ISODate);
    }
    return obj;
}

PackageExpiry readPackage(const Object& obj)
{
    const auto source = text(obj, "source");
    if (source == "printedDate") {
        PrintedDate printed{date(obj, "packageDueDate"), std::nullopt};
        if (obj.contains("productionDate"))
            printed.productionDate = date(obj, "productionDate");
        return PackageExpiry(printed);
    }
    if (source != "duration")
        invalid("未知包装日期来源");
    const auto unit = text(obj, "shelfLifeUnit");
    ShelfLifeUnit kind;
    if (unit == "day") kind = ShelfLifeUnit::Day;
    else if (unit == "month") kind = ShelfLifeUnit::Month;
    else if (unit == "year") kind = ShelfLifeUnit::Year;
    else invalid("保质期单位无效");
    return PackageExpiry(ShelfLife{date(obj, "productionDate"), number(obj, "shelfLifeValue"), kind});
}

Object writeItem(const FoodItem& item)
{
    const auto& data = item.data();
    Object obj{{"id", data.id}, {"name", data.name}, {"quantity", data.quantity},
               {"unit", data.unit}, {"entryDate", data.entryDate.toString(Qt::ISODate)},
               {"notes", data.notes}, {"tags", Array::fromStringList(data.tags)}};
    if (const auto& plan = data.reminderPlan) {
        Object reminder{{"content", plan->content}, {"enabled", plan->enabled},
                        {"intervalDays", plan->intervalDays}};
        if (plan->lastCompletedDate)
            reminder["lastCompletedDate"] = plan->lastCompletedDate->toString(Qt::ISODate);
        obj["reminderPlan"] = reminder;
    }
    switch (item.managementType()) {
    case ManagementType::CustomPeriod:
        obj["managementType"] = "CustomPeriod";
        obj["storageDays"] = dynamic_cast<const CustomPeriodItem&>(item).storageDays();
        break;
    case ManagementType::SealedPackaged:
        obj["managementType"] = "SealedPackaged";
        obj["packageExpiry"] = writePackage(dynamic_cast<const SealedPackagedItem&>(item).packageExpiry());
        break;
    case ManagementType::OpenedPackaged: {
        const auto& opened = dynamic_cast<const OpenedPackagedItem&>(item);
        obj["managementType"] = "OpenedPackaged";
        obj["packageExpiry"] = writePackage(opened.packageExpiry());
        obj["openedDate"] = opened.openedDate().toString(Qt::ISODate);
        obj["openedDays"] = opened.openedDays();
        break;
    }
    case ManagementType::HomemadeCooked: {
        const auto& cooked = dynamic_cast<const HomemadeCookedItem&>(item);
        obj["managementType"] = "HomemadeCooked";
        obj["madeDate"] = cooked.madeDate().toString(Qt::ISODate);
        obj["storageDays"] = cooked.storageDays();
        break;
    }
    case ManagementType::PeriodicReminder:
        obj["managementType"] = "PeriodicReminder";
        break;
    }
    return obj;
}

Refrigerator::Item readItem(const Object& obj, const InventoryState& state, QDate today)
{
    FoodData data{text(obj, "name"), date(obj, "entryDate"), obj.value("quantity").toDouble(),
                  text(obj, "unit"), text(obj, "id")};
    if (obj.contains("notes") && !obj.value("notes").isString())
        invalid("备注必须是字符串");
    data.notes = obj.value("notes").toString();
    if (obj.contains("tags"))
        data.tags = strings(obj, "tags");
    for (const auto& tag : data.tags)
        if (!state.tags.contains(tag))
            invalid("标签不存在 " + tag);
    if (obj.contains("reminderPlan")) {
        const auto plan = obj.value("reminderPlan").toObject();
        if (!plan.value("enabled").isBool())
            invalid("检查计划 enabled 必须为布尔值");
        data.reminderPlan = ReminderPlan{text(plan, "content"), number(plan, "intervalDays"),
                                         plan.value("enabled").toBool()};
        if (plan.contains("lastCompletedDate"))
            data.reminderPlan->lastCompletedDate = date(plan, "lastCompletedDate");
    }

    const auto type = text(obj, "managementType");
    if (type == "CustomPeriod")
        return std::make_unique<CustomPeriodItem>(data, number(obj, "storageDays"), today);
    if (type == "HomemadeCooked")
        return std::make_unique<HomemadeCookedItem>(data, date(obj, "madeDate"), number(obj, "storageDays"), today);
    if (type == "PeriodicReminder")
        return std::make_unique<PeriodicReminderItem>(data, today);
    if (type == "SealedPackaged")
        return std::make_unique<SealedPackagedItem>(data, readPackage(obj.value("packageExpiry").toObject()), today);
    if (type == "OpenedPackaged")
        return std::make_unique<OpenedPackagedItem>(data, readPackage(obj.value("packageExpiry").toObject()),
                                                    date(obj, "openedDate"), number(obj, "openedDays"), today);
    invalid("未知管理类型 " + type);
}
}

QByteArray InventoryJson::encode(const InventoryState& state)
{
    Array foods, tags;
    for (const auto& id : state.fridge.search())
        foods.append(writeItem(state.fridge.at(id)));
    for (auto it = state.tags.cbegin(); it != state.tags.cend(); ++it)
        tags.append(Object{{"tagId", it.key()}, {"name", it.value()}});
    Object root{{"schemaVersion", 1}, {"foods", foods}, {"tags", tags},
                {"knownFoodNames", Array::fromStringList(state.fridge.knownFoodNames())},
                {"settings", Object{{"expiryWarningDays", state.expiryWarningDays}}}};
    return QJsonDocument(root).toJson();
}

std::unique_ptr<InventoryState> InventoryJson::decode(const QByteArray& bytes)
{
    QJsonParseError error;
    const auto doc = QJsonDocument::fromJson(bytes, &error);
    if (error.error != QJsonParseError::NoError)
        invalid(QString("JSON 解析失败，字节位置 %1，%2").arg(error.offset).arg(error.errorString()));
    const auto root = doc.object();
    if (number(root, "schemaVersion") != 1)
        invalid("不支持此数据版本");
    auto result = std::make_unique<InventoryState>();
    result->expiryWarningDays = number(root.value("settings").toObject(), "expiryWarningDays");
    for (const auto& entry : array(root, "tags")) {
        const auto tag = entry.toObject();
        auto id = text(tag, "tagId");
        if (result->tags.contains(id))
            invalid("标签 ID 重复 " + id);
        result->tags.insert(id, text(tag, "name"));
    }
    result->fridge.restoreKnownNames(strings(root, "knownFoodNames"));
    const auto today = QDate::currentDate();
    int row = 0;
    for (const auto& entry : array(root, "foods")) {
        ++row;
        const auto obj = entry.toObject();
        try {
            result->fridge.add(readItem(obj, *result, today));
        } catch (const std::exception& ex) {
            invalid(QString("第 %1 条批次（%2）%3").arg(row).arg(obj.value("id").toString(), QString::fromUtf8(ex.what())));
        }
    }
    return result;
}
