#include "custom_period_item.h"
#include "sealed_packaged_item.h"
#include "opened_packaged_item.h"
#include "homemade_cooked_item.h"
#include "periodic_reminder_item.h"
#include <iostream>
#include <memory>
#include <vector>

#define CHECK(condition) do { if (!(condition)) { std::cerr << "Failed line " << __LINE__ << ": " #condition; return 1; } } while (false)

template<class F>
bool rejected(F operation)
{
    try { operation(); }
    catch (const std::invalid_argument&) { return true; }
    return false;
}

int main()
{
    const auto dec = [](int day) { return QDate(2026, 12, day); };
    const auto today = dec(14);
    FoodData milk{"牛奶", dec(6), 6, "瓶"};
    milk.reminderPlan = ReminderPlan{"清点库存", 7};
    PackageExpiry printed(PrintedDate{dec(20)});
    PackageExpiry inferred(ShelfLife{dec(1), 19, ShelfLifeUnit::Day});
    CHECK(printed.dueDate() == inferred.dueDate());
    CHECK(PackageExpiry(ShelfLife{QDate(2024,1,31),1,ShelfLifeUnit::Month}).dueDate() == QDate(2024,2,29));
    CHECK(PackageExpiry(ShelfLife{QDate(2024,2,29),1,ShelfLifeUnit::Year}).dueDate() == QDate(2025,2,28));

    std::vector<std::unique_ptr<FoodItem>> items;
    items.push_back(std::make_unique<CustomPeriodItem>(milk, 4, today));
    items.push_back(std::make_unique<SealedPackagedItem>(milk, printed, today));
    items.push_back(std::make_unique<OpenedPackagedItem>(milk, printed, dec(10), 3, today));
    items.push_back(std::make_unique<HomemadeCookedItem>(milk, dec(4), 3, today));
    items.push_back(std::make_unique<PeriodicReminderItem>(milk, today));
    const std::optional<QDate> expected[] = {dec(10), dec(20), dec(13), dec(7), std::nullopt};
    for (size_t i = 0; i < items.size(); ++i) {
        CHECK(items[i]->managementDueDate() == expected[i]);
        CHECK(!items[i]->managementDescription().isEmpty());
        CHECK(items[i]->nextCheckDate() == dec(13));
    }
    CHECK(items[2]->managementType() == ManagementType::OpenedPackaged);
    items[1]->completeCheck(today);
    CHECK(items[1]->nextCheckDate() == dec(21));
    CHECK(items[1]->managementDueDate() == dec(20));
    CHECK(rejected([&]{ items[1]->completeCheck(today); }));
    CHECK(OpenedPackagedItem(milk, printed, dec(5), 3, today).managementDueDate() == dec(8));
    PackageExpiry expired(PrintedDate{dec(10)});
    CHECK(OpenedPackagedItem(milk, expired, dec(12), 3, today).managementDueDate() == dec(10));
    CHECK(rejected([&]{ CustomPeriodItem(milk, 0, today); }));
    CHECK(rejected([&]{ HomemadeCookedItem(milk, dec(7), 1, today); }));
    CHECK(rejected([&]{ OpenedPackagedItem(milk, printed, dec(15), 2, today); }));
    CHECK(rejected([&]{ SealedPackagedItem(milk, printed, dec(5)); }));
    milk.reminderPlan->enabled = false;
    CHECK(!CustomPeriodItem(milk, 1, today).nextCheckDate());
    CHECK(rejected([&]{ PeriodicReminderItem(milk, today); }));
    milk.reminderPlan.reset();
    CHECK(rejected([&]{ PeriodicReminderItem(milk, today); }));
    milk.quantity = 0;
    CHECK(rejected([&]{ CustomPeriodItem(milk, 1, today); }));
}

