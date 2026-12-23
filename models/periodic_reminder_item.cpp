#include "periodic_reminder_item.h"
#include "date_rules.h"

PeriodicReminderItem::PeriodicReminderItem(const FoodData& data, QDate today)
    : FoodItem(data, today)
{
    if (!data.reminderPlan || !data.reminderPlan->enabled)
        throw std::invalid_argument("定期提醒食材必须启用检查计划");
}

std::optional<QDate> PeriodicReminderItem::managementDueDate() const
{
    return std::nullopt;
}

