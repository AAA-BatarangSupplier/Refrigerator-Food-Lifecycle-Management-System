#include "main_window.h"
#include "reminder_center_page.h"
#include "priority_engine.h"
#include "reminder_manager.h"
#include "custom_period_item.h"
#include "periodic_reminder_item.h"
#include <QApplication>
#include <QLockFile>
#include <QPushButton>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTreeWidget>
#include <QTableWidget>
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { std::cerr << "Failed line " << __LINE__ << ": " #expr; return 1; } } while (false)

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const auto path = dir.filePath("reminders.json");
    const auto today = QDate::currentDate();
    DataManager manager(path);
    manager.update([&](InventoryState& state) {
        FoodData data{"牛奶", today.addDays(-8), 1, "瓶", "A"};
        auto add = [&](QString id, int days) {
            data.id = id;
            state.fridge.add(std::make_unique<CustomPeriodItem>(data, days, today));
        };
        add("soon", 11);
        add("now", 8);
        add("later", 12);
        data.reminderPlan = ReminderPlan{"检查牛奶", 7};
        add("past", 7);
        data.id = "check";
        data.reminderPlan->intervalDays = 8;
        state.fridge.add(std::make_unique<PeriodicReminderItem>(data, today));
        data.reminderPlan->enabled = false;
        add("disabled", 20);
    });
    const auto& fridge = manager.state().fridge;
    auto lists = PriorityEngine::build(fridge, today, 3);
    CHECK(lists.overdue.size() == 1 && lists.overdue.front().id == "past");
    CHECK(lists.priority.size() == 2 && lists.priority.front().id == "now");
    CHECK(lists.priority.back().id == "soon");
    CHECK(PriorityEngine::build(fridge, today, 0).priority.size() == 1);
    auto tomorrow = PriorityEngine::build(fridge, today.addDays(1), 3);
    CHECK(tomorrow.overdue.size() == 2 && tomorrow.priority.size() == 2);
    auto pending = ReminderManager::pending(fridge, today);
    CHECK(pending.size() == 2 && pending[0].id == "past" && pending[1].id == "check");
    CHECK(ReminderManager::pending(fridge, today.addDays(10)).front().due == today.addDays(-1));

    MainWindow window(manager);
    window.show();
    auto* tabs = qobject_cast<QTabWidget*>(window.centralWidget());
    auto* shortcut = window.findChild<QPushButton*>("overview1");
    CHECK(shortcut && shortcut->isVisible());
    shortcut->click();
    CHECK(tabs->currentIndex() == 1);
    CHECK(window.findChild<QTabWidget*>("reminderLists")->currentIndex() == 1);
    auto* listsTab = window.findChild<QTabWidget*>("reminderLists");
    auto* checks = window.findChild<QTreeWidget*>("checkList");
    auto* priority = window.findChild<QTreeWidget*>("priorityList");
    auto* expired = window.findChild<QTreeWidget*>("overdueList");
    auto* inventory = window.findChild<QTableWidget*>();
    CHECK(tabs->tabText(1).contains("5"));
    CHECK(expired->topLevelItem(0)->text(4).contains("1 天"));
    CHECK(priority->topLevelItem(0)->text(4) == "今日到期");
    CHECK(priority->topLevelItem(1)->text(4) == "剩余 3 天");
    listsTab->setCurrentIndex(2);
    CHECK(checks->topLevelItemCount() == 2);
    auto finish = [&] {
        auto* button = checks->itemWidget(checks->topLevelItem(0), 5)->findChild<QPushButton*>();
        button->click();
    };
    QLockFile lock(path + ".lock");
    CHECK(lock.tryLock());
    finish();
    CHECK(checks->topLevelItemCount() == 2);
    lock.unlock();
    finish();
    CHECK(checks->topLevelItemCount() == 1 && checks->topLevelItem(0)->text(4) == "今日待检查");
    CHECK(expired->topLevelItem(0)->data(0, Qt::UserRole).toString() == "past");
    CHECK(inventory->item(3, 5)->text() == today.addDays(7).toString(Qt::ISODate));
    DataManager restart(path);
    CHECK(restart.state().fridge.at("past").nextCheckDate() == today.addDays(7));
    CHECK(restart.state().fridge.at("past").managementDueDate() == today.addDays(-1));
    bool stale = false;
    try {
        restart.update([&](InventoryState& state) {
            ReminderManager::complete(state.fridge, pending.front(), today.addDays(7));
        });
    } catch (const std::invalid_argument&) { stale = true; }
    CHECK(stale);
    finish();
    CHECK(listsTab->tabText(2).contains("0") && tabs->tabText(1).contains("3"));
    manager.update([](InventoryState& state) {
        state.expiryWarningDays = 0;
        state.fridge.remove("past");
    });
    tabs->setCurrentIndex(0);
    CHECK(tabs->tabText(1).contains("1") && listsTab->tabText(0).contains("0"));
}
