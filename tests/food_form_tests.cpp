#include "dialogs/food_form_dialog.h"
#include "main_window.h"
#include <QApplication>
#include <QCalendarWidget>
#include "theme.h"
#include <QCheckBox>
#include <QComboBox>
#include <QDateEdit>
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
    QApplication::setStyle("Fusion");
    auto dark = app.palette();
    dark.setColor(QPalette::Base, Qt::black);
    dark.setColor(QPalette::Window, Qt::black);
    dark.setColor(QPalette::AlternateBase, Qt::black);
    app.setPalette(dark);
    Theme::applyLightPalette();
    QTemporaryDir dir;
    CHECK(dir.isValid());
    const auto path = dir.filePath("test.json");
    DataManager db(path);
    MainWindow window(db);
    window.show();
    auto* table = window.findChild<QTableWidget*>();
    auto* edit = window.findChild<QPushButton*>("editFood");
    CHECK(!edit->isEnabled() && table->rowCount() == 0);
    QTimer::singleShot(0, &window, [&]{
        auto* form = window.findChild<FoodFormDialog*>();
        form->findChild<QLineEdit*>("name")->setText("牛奶");
        form->findChild<QComboBox*>("unit")->setCurrentIndex(1);
        form->findChild<QComboBox*>("type")->setCurrentIndex(1);
        form->findChild<QDateEdit*>("printed")->setDate(QDate::currentDate().addDays(10));
        form->findChild<QPushButton*>("save")->click();
        if (form->isVisible()) form->reject();
    });
    window.findChild<QPushButton*>("addFood")->click();
    CHECK(table->rowCount() == 1 && edit->isEnabled());
    const auto id = table->item(0,0)->data(Qt::UserRole).toString();
    FoodFormDialog form(db);
    form.show();
    auto* name = form.findChild<QLineEdit*>("name");
    auto* unit = form.findChild<QComboBox*>("unit");
    auto* type = form.findChild<QComboBox*>("type");
    for (auto* box : {unit, type, window.findChild<QComboBox*>("categoryFilter")}) {
        box->showPopup();
        app.processEvents();
        CHECK(box->view()->palette().base().color() == QColor(Qt::white));
        CHECK(box->view()->palette().text().color().lightness() < 128);
        box->hidePopup();
    }
    auto* calendar = form.findChild<QDateEdit*>("entry")->calendarWidget();
    auto* grid = calendar->findChild<QAbstractItemView*>();
    CHECK(grid && grid->palette().base().color() == QColor(Qt::white));
    CHECK(grid->palette().alternateBase().color() == QColor(Qt::white));
    auto* qty = form.findChild<QLineEdit*>("quantity");
    auto* save = form.findChild<QPushButton*>("save");
    auto* more = form.findChild<QPushButton*>("more");
    auto* plan = form.findChild<QCheckBox*>("plan");
    auto* interval = form.findChild<QSpinBox*>("interval");
    auto* content = form.findChild<QLineEdit*>("content");
    auto* storage = form.findChild<QSpinBox*>("storageDays");
    auto* source = form.findChild<QComboBox*>("source");
    CHECK(type->currentIndex() == -1 && !storage->isVisible());
    for (int kind : {0,2,3,4}) {
        name->setText("牛奶");
        qty->setText("0.5");
        unit->setCurrentIndex(1);
        type->setCurrentIndex(kind);
        CHECK(storage->isVisible() == (kind == 0 || kind == 3));
        CHECK(source->isVisible() == (kind == 2));
        if (kind == 2) {
            source->setCurrentIndex(1);
            auto* life = form.findChild<QSpinBox*>("life");
            CHECK(life->isVisible() && !form.findChild<QDateEdit*>("printed")->isVisible());
            life->setValue(10);
            form.findChild<QSpinBox*>("openedDays")->setValue(3);
        }
        if (kind == 4) {
            CHECK(!plan->isVisible() && content->isVisible());
            content->setText("检查");
            interval->setValue(2);
        }
        if (kind == 0) {
            save->click();
            CHECK(form.isVisible() && db.state().fridge.size() == 1);
            storage->setValue(4);
            QLockFile lock(path + ".lock");
            CHECK(lock.tryLock());
            more->click();
            CHECK(db.state().fridge.size() == 1 && name->text() == "牛奶" && more->isEnabled());
        }
        if (kind == 3) storage->setValue(2);
        more->click();
        CHECK(name->text().isEmpty() && qty->text() == "1" && unit->currentIndex() == -1);
        CHECK(type->currentIndex() == -1 && interval->value() == 0 && storage->value() == 0);
    }
    form.reject();
    CHECK(db.state().fridge.size() == 5);
    QTimer::singleShot(0, &window, [&]{
        auto* dialog = window.findChild<FoodFormDialog*>();
        dialog->findChild<QLineEdit*>("quantity")->setText("6");
        dialog->findChild<QPushButton*>("save")->click();
        if (dialog->isVisible()) dialog->reject();
    });
    edit->click();
    CHECK(table->rowCount() == 5 && table->item(0,1)->text() == "6");
    DataManager restart(path);
    CHECK(restart.state().fridge.at(id).data().quantity == 6);
    CHECK(restart.state().fridge.search("牛奶").size() == 5);
    for (const auto& key : restart.state().fridge.search()) {
        const auto& item = restart.state().fridge.at(key);
        if (key != id) CHECK(item.data().quantity == 0.5);
        FoodFormDialog dialog(restart, key);
        CHECK(dialog.findChild<QComboBox*>("type")->currentIndex() == static_cast<int>(item.managementType()));
        CHECK(dialog.findChild<QLineEdit*>("name")->text() == "牛奶");
        CHECK(dialog.findChild<QPushButton*>("more")->isHidden());
        if (item.managementType() == ManagementType::OpenedPackaged) {
            CHECK(dialog.findChild<QSpinBox*>("openedDays")->value() == 3);
            CHECK(dialog.findChild<QComboBox*>("source")->currentIndex() == 1);
        }
    }
}
