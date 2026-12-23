#include "homemade_cooked_item.h"
#include "date_rules.h"

HomemadeCookedItem::HomemadeCookedItem(const FoodData& data, QDate madeDate, int storageDays, QDate today)
    : FoodItem(data, today), madeDate_(madeDate), storageDays_(storageDays)
{
    if (DateRules::checked(madeDate) > data.entryDate)
        throw std::invalid_argument("制作日不能晚于入库日");
    managementDueDate(); // 构造时验证期限和结果日期。
}

std::optional<QDate> HomemadeCookedItem::managementDueDate() const
{
    return DateRules::afterDays(madeDate_, storageDays_);
}

