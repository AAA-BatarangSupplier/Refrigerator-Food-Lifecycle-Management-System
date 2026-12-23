#pragma once
#include "data_manager.h"
#include "alert_manager.h"
#include <QWidget>
#include <array>

class QTabWidget;
class QTreeWidget;
class QLabel;

class ReminderCenterPage : public QWidget {
    Q_OBJECT
public:
    explicit ReminderCenterPage(DataManager& manager, QWidget* parent = nullptr);
    int refresh(QDate today);
    void showList(int index);
    int listCount(int index) const { return counts_.at(index); }

signals:
    void inventoryChanged();

private:
    void display(int index, const std::vector<DueBatch>& rows, QDate today);
    void complete(DueBatch task);
    void details(const QString& id);
    DataManager& manager_;
    std::array<int,3> counts_{};
    QTabWidget* tabs_;
    QTreeWidget* tables_[3];
    QLabel* info_;
    QLabel* feedback_;
};
