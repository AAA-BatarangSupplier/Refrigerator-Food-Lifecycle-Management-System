#include "main_window.h"
#include "dialogs/delete_dialog.h"
#include "dialogs/open_package_dialog.h"
#include "sealed_packaged_item.h"
#include <QApplication>
#include <QCheckBox>
#include <QLabel>
#include <QLineEdit>
#include <QLockFile>
#include <QPushButton>
#include <QSpinBox>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { std::cerr << "Failed line " << __LINE__ << ": " #expr; return 1; } } while (false)

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QTemporaryDir temp;
    CHECK(temp.isValid());
    const auto path = temp.filePath("batch.json");
    DataManager db(path);
    const auto today = QDate::currentDate();
    db.update([&](InventoryState& state) {
        FoodData milk{"牛奶", today.addDays(-4), 6, "瓶", "B01"};
        milk.reminderPlan = ReminderPlan{"检查", 7};
        const PackageExpiry expiry(PrintedDate{today.addDays(10)});
        state.fridge.add(std::make_unique<SealedPackagedItem>(milk, expiry));
    });
    MainWindow window(db);
    window.show();
    auto* table = window.findChild<QTableWidget*>();
    auto* open = window.findChild<QPushButton*>("openFood");
    auto* remove = window.findChild<QPushButton*>("deleteFood");
    CHECK(!remove->isEnabled() && !open->isVisible());
    table->selectRow(0);
    CHECK(open->isVisible() && remove->isEnabled());
    {
        OpenPackageDialog dialog(db, "B01");
        auto* qty = dialog.findChild<QLineEdit*>("amount");
        auto* confirm = dialog.findChild<QPushButton*>("confirm");
        dialog.findChild<QSpinBox*>("openedDays")->setValue(3);
        qty->setText("7");
        CHECK(!confirm->isEnabled());
        qty->setText("1");
        auto* plan = dialog.findChild<QCheckBox*>();
        plan->setChecked(true);
        CHECK(!confirm->isEnabled());
        plan->setChecked(false);
        CHECK(confirm->isEnabled());
        CHECK(dialog.findChild<QLabel*>("summary")->text().contains("5 瓶"));
        dialog.reject();
        CHECK(db.state().fridge.at("B01").data().quantity == 6);
    }
    auto act = [&](QPushButton* button, QString amount) {
        QTimer::singleShot(0, &window, [amount]{
            auto* dialog = QApplication::activeModalWidget();
            if (!amount.isEmpty()) dialog->findChild<QLineEdit*>("amount")->setText(amount);
            if (auto* days = dialog->findChild<QSpinBox*>("openedDays")) days->setValue(3);
            dialog->findChild<QPushButton*>("confirm")->click();
            if (dialog->isVisible()) dialog->close();
        });
        button->click();
    };
    act(open, "1");
    CHECK(table->rowCount() == 2 && !open->isVisible());
    const auto split = table->item(1,0)->data(Qt::UserRole).toString();
    DataManager restart(path);
    CHECK(restart.state().fridge.at(split).data().quantity == 1);
    CHECK(restart.state().fridge.at(split).managementDueDate() == today.addDays(3));
    CHECK(!restart.state().fridge.at(split).nextCheckDate());
    CHECK(restart.state().fridge.at("B01").data().quantity == 5);
    act(remove, {});
    CHECK(table->rowCount() == 1 && !remove->isEnabled());
    table->selectRow(0);
    act(remove, "2");
    CHECK(table->item(0,1)->text() == "3" && open->isVisible());
    act(open, {});
    CHECK(!open->isVisible() && table->rowCount() == 1);
    CHECK(db.state().fridge.at("B01").nextCheckDate() == today.addDays(3));
    CHECK(db.state().fridge.at("B01").managementType() == ManagementType::OpenedPackaged);
    DeleteDialog dialog(db, "B01");
    auto* qty = dialog.findChild<QLineEdit*>("amount");
    auto* confirm = dialog.findChild<QPushButton*>("confirm");
    qty->setText("0");
    CHECK(!confirm->isEnabled());
    qty->setText("1");
    QLockFile lock(path + ".lock");
    CHECK(lock.tryLock());
    confirm->click();
    CHECK(confirm->isEnabled() && qty->text() == "1");
    CHECK(DataManager(path).state().fridge.at("B01").data().quantity == 3);
    lock.unlock();
    confirm->click();
    CHECK(DataManager(path).state().fridge.at("B01").data().quantity == 2);
    act(remove, {});
    DataManager finalState(path);
    CHECK(finalState.state().fridge.size() == 0);
    CHECK(finalState.state().fridge.knownFoodNames().contains("牛奶"));
}
