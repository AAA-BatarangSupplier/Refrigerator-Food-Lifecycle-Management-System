#include "data_manager.h"
#include "custom_period_item.h"
#include "homemade_cooked_item.h"
#include "opened_packaged_item.h"
#include "periodic_reminder_item.h"
#include "sealed_packaged_item.h"
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLockFile>
#include <QTemporaryDir>
#include <iostream>
#include <QDir>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

#define CHECK(expr) do { if (!(expr)) { std::cerr << "Failed line " << __LINE__ << ": " #expr; return 1; } } while (false)

template<class F>
bool fails(F action)
{
    try { action(); }
    catch (const std::exception&) { return true; }
    return false;
}

int main()
{
    QTemporaryDir temp;
    CHECK(temp.isValid());
    const auto path = temp.filePath("冰箱数据/refrigerator.json");
    auto read = [&]() {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) throw std::runtime_error("read");
        return file.readAll();
    };
    DataManager db(path);
    CHECK(db.state().fridge.size() == 0 && db.state().expiryWarningDays == 3);
    const auto dec = [](int day) { return QDate(2020, 12, day); };
    db.update([&](InventoryState& state) {
        state.tags.insert("T01", "乳制品");
        state.expiryWarningDays = 0;
        FoodData milk{"牛奶", dec(6), 6, "瓶", "B01"};
        milk.notes = "冷藏";
        milk.tags = QStringList{"T01"};
        milk.reminderPlan = ReminderPlan{"清点库存", 7};
        auto& fridge = state.fridge;
        fridge.add(std::make_unique<SealedPackagedItem>(milk, PackageExpiry(PrintedDate{dec(20)})));
        fridge.add(std::make_unique<CustomPeriodItem>(FoodData{"苹果", dec(1), 0.5, "千克", "A"}, 2));
        fridge.add(std::make_unique<HomemadeCookedItem>(FoodData{"汤", dec(3), 1, "碗", "B"}, dec(2), 3));
        milk.id = "C";
        fridge.add(std::make_unique<PeriodicReminderItem>(milk));
        milk.id = "D";
        fridge.add(std::make_unique<SealedPackagedItem>(milk,
            PackageExpiry(ShelfLife{dec(1), 1, ShelfLifeUnit::Month})));
    });
    DataManager stale(path);
    QString opened;
    db.update([&](InventoryState& state) {
        opened = state.fridge.openPackage("B01", 1, dec(10), 3, dec(10));
        state.fridge.completeCheck("B01", dec(14));
    });
    DataManager restart(path);
    const auto& inventory = restart.state().fridge;
    CHECK(inventory.size() == 6 && restart.state().expiryWarningDays == 0);
    CHECK(restart.state().tags.value("T01") == "乳制品");
    CHECK(inventory.at("B01").data().quantity == 5 && inventory.at("B01").nextCheckDate() == dec(21));
    CHECK(inventory.at(opened).managementDueDate() == dec(13) && !inventory.at(opened).nextCheckDate());
    CHECK(inventory.at(opened).data().notes == "冷藏" && inventory.at(opened).data().tags.contains("T01"));
    CHECK(inventory.at("A").managementDueDate() == dec(3) && inventory.at("A").data().quantity == 0.5);
    CHECK(inventory.at("B").managementDueDate() == dec(5));
    CHECK(!inventory.at("C").managementDueDate() && inventory.at("C").nextCheckDate() == dec(13));
    CHECK(inventory.at("D").managementDueDate() == QDate(2021, 1, 1));

    const auto original = read();
    auto eraseApple = [](InventoryState& state) { state.fridge.remove("A"); };
    CHECK(fails([&]{ stale.update(eraseApple); }));
    CHECK(fails([&]{ db.update([](InventoryState& s){ s.tags.clear(); }); }));
    QLockFile lock(path + ".lock");
    CHECK(lock.tryLock());
    CHECK(fails([&]{ db.update(eraseApple); }));
    lock.unlock();
    CHECK(read() == original && db.state().fridge.size() == 6);
#ifdef Q_OS_WIN
    // 只允许读共享，临时文件可写，但 Windows 会拒绝替换目标文件。
    HANDLE held = CreateFileW(reinterpret_cast<LPCWSTR>(path.utf16()), GENERIC_READ,
                              FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    CHECK(held != INVALID_HANDLE_VALUE);
    const bool blocked = fails([&]{ db.update(eraseApple); });
    CloseHandle(held);
    CHECK(blocked && read() == original && db.state().fridge.size() == 6);
    CHECK(QFileInfo(path).dir().entryList({"*.tmp"}, QDir::Files).isEmpty());
#endif
    db.update(eraseApple);
    DataManager deleted(path);
    CHECK(deleted.state().fridge.size() == 5 && deleted.state().fridge.knownFoodNames().contains("苹果"));

    auto corrupt = [&](const QByteArray& bytes) {
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly) || file.write(bytes) != bytes.size()) return false;
        file.close();
        return fails([&]{ DataManager bad(path); }) && read() == bytes;
    };
    CHECK(corrupt("") && corrupt("{bad"));
    auto root = QJsonDocument::fromJson(original).object();
    root["schemaVersion"] = 2;
    CHECK(corrupt(QJsonDocument(root).toJson()));
    root["schemaVersion"] = 1;
    auto foods = root.value("foods").toArray();
    foods.append(foods.first().toObject());
    root["foods"] = foods;
    CHECK(corrupt(QJsonDocument(root).toJson()));
    CHECK(fails([&]{ db.update([](InventoryState& s){ s.fridge.remove("B"); }); }));
    CHECK(db.state().fridge.size() == 5);
}
