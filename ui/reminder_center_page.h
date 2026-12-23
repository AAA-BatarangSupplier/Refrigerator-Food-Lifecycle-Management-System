#pragma once
#include "data_manager.h"
#include "alert_manager.h"
#include <QWidget>

class QTabWidget;
class QTreeWidget;
class QLabel;

class ReminderCenterPage : public QWidget {
    Q_OBJECT
public:
    explicit ReminderCenterPage(DataManager& manager, QWidget* parent = nullptr);
    int refresh(QDate today);

signals:
    void inventoryChanged();

private:
    void display(int index, const std::vector<DueBatch>& rows, QDate today);
    void complete(DueBatch task);
    void details(const QString& id);
    DataManager& manager_;
    QTabWidget* tabs_;
    QTreeWidget* tables_[3];
    QLabel* info_;
    QLabel* feedback_;
};
