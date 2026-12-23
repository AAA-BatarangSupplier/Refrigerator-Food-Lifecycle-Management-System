#include "refrigerator.h"
#include "sealed_packaged_item.h"
#include "opened_packaged_item.h"
#include "custom_period_item.h"
#include <iostream>
#include <limits>
#include <stdexcept>

#define CHECK(expr) do { if (!(expr)) { std::cerr << "Line " << __LINE__ << ": " #expr; return 1; } } while (false)

template<class Error = std::invalid_argument, class Operation>
bool rejected(Operation operation)
{
    try { operation(); }
    catch (const Error&) { return true; }
    return false;
}

int main()
{
    const auto dec = [](int day) { return QDate(2026, 12, day); };
    const auto today = dec(14);
    Refrigerator fridge;
    FoodData milk{"牛奶", dec(6), 6, "瓶", "B01"};
    milk.tags = QStringList{"T01"};
    milk.notes = "冷藏";
    milk.reminderPlan = ReminderPlan{"清点库存", 7};
    PackageExpiry expiry(PrintedDate{dec(20)});
    auto sealed = [&] { return std::make_unique<SealedPackagedItem>(milk, expiry, today); };
    const auto id = fridge.add(sealed());
    CHECK(id == "B01");
    CHECK(rejected([&]{ fridge.add(sealed()); }));
    CHECK(rejected([&]{ fridge.add(nullptr); }));
    CHECK(rejected<std::out_of_range>([&]{ fridge.at("missing"); }));
    CHECK(rejected([&]{ fridge.edit(id, std::make_unique<OpenedPackagedItem>(
        milk, expiry, dec(10), 3, today)); }));

    for (double bad : {0.0, -1.0, 7.0, std::numeric_limits<double>::quiet_NaN(),
                       std::numeric_limits<double>::infinity()}) {
        CHECK(rejected([&]{ fridge.remove(id, bad); }));
        CHECK(rejected([&]{ fridge.openPackage(id, bad, dec(10), 3, today); }));
    }
    CHECK(rejected([&]{ fridge.openPackage(id, 1, dec(5), 3, today); }));
    CHECK(rejected([&]{ fridge.openPackage(id, 1, dec(15), 3, today); }));
    CHECK(rejected([&]{ fridge.openPackage(id, 1, dec(10), 0, today); }));
    CHECK(rejected([&]{ fridge.openPackage(id, 1, dec(10), 3, today, ReminderPlan{"检查", 0}); }));
    CHECK(fridge.size() == 1 && fridge.at(id).data().quantity == 6);

    // 设计文档 4.4 和 9.5 的牛奶批次。
    const auto opened = fridge.openPackage(id, 1, dec(10), 3, today);
    CHECK(opened != id && fridge.size() == 2);
    CHECK(fridge.at(id).data().quantity == 5 && fridge.at(opened).data().quantity == 1);
    CHECK(fridge.at(id).managementDueDate() == dec(20));
    CHECK(fridge.at(opened).managementDueDate() == dec(13));
    CHECK(fridge.at(id).nextCheckDate() == dec(13) && !fridge.at(opened).nextCheckDate());
    CHECK(fridge.at(opened).data().notes == milk.notes);
    CHECK(fridge.search("奶").size() == 2);
    CHECK(fridge.search("牛", ManagementType::OpenedPackaged, "T01") == QStringList{opened});
    CHECK(fridge.search("牛", {}, "T02").isEmpty());
    CHECK(rejected([&]{ fridge.openPackage(opened, 1, dec(12), 2, today); }));
    fridge.completeCheck(id, today);
    CHECK(fridge.at(id).nextCheckDate() == dec(21));
    CHECK(rejected([&]{ fridge.completeCheck(id, today); }));
    fridge.remove(opened);
    fridge.remove(id, 2);
    CHECK(fridge.at(id).data().quantity == 3 && fridge.at(id).nextCheckDate() == dec(21));
    CHECK(rejected<std::out_of_range>([&]{ fridge.remove(opened); }));
    CHECK(fridge.openPackage(id, 3, today, 10, today) == id);
    CHECK(fridge.at(id).managementType() == ManagementType::OpenedPackaged);
    CHECK(fridge.at(id).managementDueDate() == dec(20));
    CHECK(fridge.at(id).nextCheckDate() == dec(21));
    fridge.remove(id, 3);
    CHECK(fridge.size() == 0 && fridge.knownFoodNames() == QStringList{"牛奶"});

    fridge.add(sealed());
    auto split = fridge.openPackage(id, 2, dec(10), 3, today, ReminderPlan{"检查开封瓶", 2});
    CHECK(fridge.at(split).nextCheckDate() == dec(8));
    CHECK(fridge.at(id).nextCheckDate() == dec(13));
    FoodData fruit{"苹果", dec(6), 0.3, "千克"};
    auto fruitItem = [&] { return std::make_unique<CustomPeriodItem>(fruit, 4, today); };
    CHECK(rejected([&]{ fridge.edit(id, fruitItem()); }));
    fridge.add(fruitItem());
    fruit.name = "青苹果";
    fridge.edit(fruit.id, fruitItem());
    CHECK(fridge.at(fruit.id).data().name == fruit.name);
    fridge.remove(fruit.id, 0.1);
    fridge.remove(fruit.id, 0.2);
    CHECK(fridge.search("苹果").isEmpty());
    CHECK(fridge.knownFoodNames().contains("青苹果"));
}
