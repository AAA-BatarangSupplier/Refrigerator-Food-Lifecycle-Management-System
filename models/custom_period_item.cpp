#include "custom_period_item.h"
#include "date_rules.h"

CustomPeriodItem::CustomPeriodItem(const FoodData& data, int storageDays, QDate today)
    : FoodItem(data, today), storageDays_(storageDays)
{
    managementDueDate(); // 构造时验证期限和结果日期。
}

std::optional<QDate> CustomPeriodItem::managementDueDate() const
{
    return DateRules::afterDays(data().entryDate, storageDays_);
}

