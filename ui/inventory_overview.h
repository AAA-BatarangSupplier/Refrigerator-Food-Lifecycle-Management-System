#pragma once
#include <QWidget>
#include <array>
class QLabel;

class InventoryOverview : public QWidget {
    Q_OBJECT
public:
    explicit InventoryOverview(QWidget* parent = nullptr);
    void updateCounts(int total, int priority, int overdue, int checks);
signals:
    void navigate(int list);
private:
    std::array<QLabel*,4> values_;
};
