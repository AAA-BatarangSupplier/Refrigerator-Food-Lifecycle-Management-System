#include "refrigerator.h"
#include "opened_packaged_item.h"
#include "sealed_packaged_item.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

// 处理 0.3 - 0.1 等浮点运算留下的舍入误差。
double Refrigerator::remainderAfter(double stock, double amount)
{
    if (!std::isfinite(amount) || amount <= 0)
        throw std::invalid_argument("操作数量必须为有限正数");
    const double rest = stock - amount;
    if (std::abs(rest) <= 4 * std::numeric_limits<double>::epsilon() * stock)
        return 0;
    if (rest < 0)
        throw std::invalid_argument("操作数量超过库存");
    if (rest == stock)
        throw std::invalid_argument("操作数量过小，无法准确扣减");
    return rest;
}

std::size_t Refrigerator::indexOf(const QString& id) const
{
    for (std::size_t i = 0; i < items_.size(); ++i) {
        if (items_[i]->data().id == id)
            return i;
    }
    throw std::out_of_range("找不到食材批次，请刷新库存");
}

const FoodItem& Refrigerator::at(const QString& id) const
{
    return *items_.at(indexOf(id));
}

QStringList Refrigerator::search(const QString& name, std::optional<ManagementType> type,
                                 const QString& tagId) const
{
    const auto keyword = name.trimmed();
    QStringList ids;
    for (const auto& item : items_) {
        const auto& data = item->data();
        if (data.name.contains(keyword, Qt::CaseInsensitive)
            && (!type || item->managementType() == *type)
            && (tagId.isEmpty() || data.tags.contains(tagId)))
            ids.append(data.id);
    }
    return ids;
}

void Refrigerator::remember(const QString& name)
{
    const auto key = name.trimmed();
    if (!names_.contains(key))
        names_.append(key);
}

void Refrigerator::detachTag(const QString& tagId)
{
    for (auto& item : items_)
        item->data_.tags.removeAll(tagId);
}

void Refrigerator::restoreKnownNames(const QStringList& names)
{
    for (const auto& name : names)
        if (!name.trimmed().isEmpty())
            remember(name);
}

QString Refrigerator::add(Item item)
{
    if (!item)
        throw std::invalid_argument("不能添加空食材");
    const auto id = item->data().id;
    if (std::any_of(items_.begin(), items_.end(), [&](const Item& other) {
            return other->data().id == id;
        }))
        throw std::invalid_argument("批次 ID 重复");

    items_.push_back(std::move(item));
    try {
        remember(items_.back()->data().name);
    } catch (...) {
        items_.pop_back();
        throw;
    }
    return id;
}

void Refrigerator::edit(const QString& id, Item replacement)
{
    auto& current = items_.at(indexOf(id));
    if (!replacement || replacement->data().id != id)
        throw std::invalid_argument("编辑时必须保留原批次 ID");
    if (current->managementType() == ManagementType::SealedPackaged
        && replacement->managementType() == ManagementType::OpenedPackaged)
        throw std::invalid_argument("请使用开封操作指定开封数量");
    remember(replacement->data().name);
    current = std::move(replacement);
}

void Refrigerator::remove(const QString& id, std::optional<double> quantity)
{
    const auto index = indexOf(id);
    auto& batch = items_.at(index)->data_;
    const double rest = remainderAfter(batch.quantity, quantity.value_or(batch.quantity));
    if (rest > 0)
        batch.quantity = rest;
    else
        items_.erase(items_.begin() + index);
}

QString Refrigerator::openPackage(const QString& id, double quantity, QDate openedDate,
                                   int openedDays, QDate today, std::optional<ReminderPlan> newPlan)
{
    const auto index = indexOf(id);
    const auto* sealed = dynamic_cast<const SealedPackagedItem*>(items_.at(index).get());
    if (!sealed)
        throw std::invalid_argument("只能开封未拆封的包装食材");
    auto data = sealed->data();
    if (!openedDate.isValid() || openedDate < data.entryDate || openedDate > today)
        throw std::invalid_argument("开封日须在入库日至今天之间");

    const double rest = remainderAfter(data.quantity, quantity);
    if (rest > 0) {
        data.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        data.quantity = quantity;
        data.reminderPlan = std::move(newPlan);
    } else if (newPlan) {
        throw std::invalid_argument("全部开封时沿用原检查计划");
    }

    // 先完成构造和校验。拆分时先添加新批次，成功后才扣减原库存。
    auto opened = std::make_unique<OpenedPackagedItem>(
        data, sealed->packageExpiry(), openedDate, openedDays, today);
    if (rest == 0) {
        items_[index] = std::move(opened);
        return data.id;
    }
    const auto newId = add(std::move(opened));
    items_[index]->data_.quantity = rest;
    return newId;
}

void Refrigerator::completeCheck(const QString& id, QDate today)
{
    items_.at(indexOf(id))->completeCheck(today);
}
