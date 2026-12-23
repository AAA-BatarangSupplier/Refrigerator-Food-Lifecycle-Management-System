#pragma once
#include "food_item.h"

class PeriodicReminderItem final : public FoodItem {
public:
    explicit PeriodicReminderItem(const FoodData& data, QDate today = QDate::currentDate());
    ManagementType managementType() const override { return ManagementType::PeriodicReminder; }
    std::optional<QDate> managementDueDate() const override;
    QString managementDescription() const override { return QStringLiteral("仅按检查计划提醒"); }
};

