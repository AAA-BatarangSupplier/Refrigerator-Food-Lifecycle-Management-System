#include "main_window.h"
#include "dialogs/tag_manager_dialog.h"
#include "tag_manager.h"
#include "custom_period_item.h"
#include "homemade_cooked_item.h"
#include <QApplication>
#include <QAction>
#include <QComboBox>
#include <QLineEdit>
#include <QLockFile>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <QTreeWidget>
#include <iostream>

#define CHECK(expr) do { if (!(expr)) { std::cerr << "Failed line " << __LINE__ << ": " #expr; return 1; } } while (false)

int main(int argc, char** argv)
{
    QApplication app(argc, argv);
    QTemporaryDir temp;
    CHECK(temp.isValid());
    auto path = temp.filePath("tags.json");
    DataManager db(path);
    db.update([](InventoryState& s) {
        const auto today = QDate::currentDate();
        TagManager::create(s, "乳制品", "T1");
        TagManager::create(s, "冷藏", "T2");
        FoodData d{"牛奶", today, 1, "瓶", "A"};
        d.tags = QStringList{"T1","T2"};
        d.reminderPlan = ReminderPlan{"检查", 3};
        s.fridge.add(std::make_unique<CustomPeriodItem>(d, 4));
        d.id = "B";
        s.fridge.add(std::make_unique<HomemadeCookedItem>(d, today, 1));
        d.id = "C";
        d.tags.clear();
        s.fridge.add(std::make_unique<CustomPeriodItem>(d, 5));
        d.id = "D";
        d.name = "酸奶";
        d.tags = QStringList{"T1"};
        s.fridge.add(std::make_unique<CustomPeriodItem>(d, 2));
    });
    MainWindow w(db);
    w.show();
    auto* search = w.findChild<QLineEdit*>("foodSearch");
    auto* category = w.findChild<QComboBox*>("categoryFilter");
    auto* tag = w.findChild<QComboBox*>("tagFilter");
    auto* table = w.findChild<QTableWidget*>();
    auto* reset = w.findChild<QPushButton*>("clearFilters");
    CHECK(table->rowCount() == 4);
    search->setText("牛奶");
    CHECK(table->rowCount() == 3);
    category->setCurrentIndex(1);
    CHECK(table->rowCount() == 2);
    tag->setCurrentIndex(tag->findData("T1"));
    CHECK(table->rowCount() == 1 && table->item(0,0)->data(Qt::UserRole) == "A");
    table->selectRow(0);
    bool renamed = false, removed = false, blocked = false;
    QTimer::singleShot(0, &w, [&] {
        auto* dialog = w.findChild<TagManagerDialog*>();
        auto* list = dialog->findChild<QTreeWidget*>("tagList");
        auto* name = dialog->findChild<QLineEdit*>("tagName");
        auto* add = dialog->findChild<QPushButton*>("createTag");
        auto* rename = dialog->findChild<QPushButton*>("renameTag");
        auto* remove = dialog->findChild<QPushButton*>("removeTag");
        name->setText("  ");
        add->click();
        name->setText(" 冷藏 ");
        add->click();
        if (list->topLevelItemCount() != 2) { dialog->reject(); return; }
        name->setText(" 早餐 ");
        add->click();
        if (list->topLevelItemCount() != 3) { dialog->reject(); return; }
        list->setCurrentItem(list->findItems("乳制品", Qt::MatchExactly).first());
        name->setText("奶类");
        QLockFile lock(path + ".lock");
        if (!lock.tryLock()) { dialog->reject(); return; }
        rename->click();
        blocked = name->text() == "奶类" && db.state().tags.value("T1") == "乳制品";
        lock.unlock();
        rename->click();
        renamed = tag->currentData() == "T1" && tag->currentText() == "奶类"
            && table->rowCount() == 1 && table->item(0,6)->text().contains("奶类");
        for (auto answer : {QMessageBox::Cancel, QMessageBox::Yes}) {
            QTimer::singleShot(0, dialog, [answer]{
                auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget());
                box->button(answer)->click();
            });
            remove->click();
            if (answer == QMessageBox::Cancel && !db.state().tags.contains("T1")) break;
        }
        removed = !db.state().tags.contains("T1") && tag->currentIndex() == 0;
        dialog->accept();
    });
    w.findChild<QAction*>("manageTags")->trigger();
    CHECK(blocked && renamed && removed);
    CHECK(search->text() == "牛奶" && category->currentIndex() == 1 && table->rowCount() == 2);
    reset->click();
    CHECK(table->rowCount() == 4 && search->text().isEmpty() && category->currentIndex() == 0);
    tag->setCurrentIndex(1);
    CHECK(table->rowCount() == 2);
    DataManager restored(path);
    CHECK(restored.state().tags.size() == 2 && restored.state().tags.values().contains("早餐"));
    CHECK(restored.state().fridge.at("A").data().tags == QStringList{"T2"});
    CHECK(restored.state().fridge.at("A").nextCheckDate().has_value());
    CHECK(restored.state().fridge.search("", {}, "T1").isEmpty());
    CHECK(restored.state().fridge.size() == 4);
}
