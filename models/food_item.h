#pragma once
#include "reminder_plan.h"
#include <QStringList>
#include <QUuid>

enum class ManagementType {
    CustomPeriod, SealedPackaged, OpenedPackaged, HomemadeCooked, PeriodicReminder
};

struct FoodData {
    QString name;
    QDate entryDate;
    double quantity;
    QString unit;
    QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    QString notes;
    QStringList tags;
    std::optional<ReminderPlan> reminderPlan;
};

class FoodItem {
public:
    virtual ~FoodItem() = default;
    virtual ManagementType managementType() const = 0;
    virtual std::optional<QDate> managementDueDate() const = 0;
    virtual QString managementDescription() const = 0;

    const FoodData& data() const { return data_; }
    std::optional<QDate> nextCheckDate() const;
    void completeCheck(QDate today = QDate::currentDate());

protected:
    explicit FoodItem(const FoodData& data, QDate today);

private:
    friend class Refrigerator; // 只有库存管理类能直接扣减批次数量。
    FoodData data_;
};

