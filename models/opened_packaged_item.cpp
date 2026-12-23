#include "opened_packaged_item.h"
#include "date_rules.h"
#include <algorithm>

OpenedPackagedItem::OpenedPackagedItem(const FoodData& data, PackageExpiry packageExpiry, QDate openedDate, int openedDays, QDate today)
    : FoodItem(data, today), packageExpiry_(packageExpiry), openedDate_(openedDate), openedDays_(openedDays)
{
    packageExpiry_.validateEntry(data.entryDate);
    const auto made = packageExpiry_.productionDate();
    if (DateRules::checked(openedDate) > today || (made && openedDate < *made))
        throw std::invalid_argument("开封日不得早于生产日或晚于今天");
    managementDueDate(); // 构造时验证期限和结果日期。
}

std::optional<QDate> OpenedPackagedItem::managementDueDate() const
{
    return std::min(packageExpiry_.dueDate(), DateRules::afterDays(openedDate_, openedDays_));
}

