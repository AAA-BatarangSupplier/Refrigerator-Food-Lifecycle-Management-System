#include "sealed_packaged_item.h"
#include "date_rules.h"

SealedPackagedItem::SealedPackagedItem(const FoodData& data, PackageExpiry packageExpiry, QDate today)
    : FoodItem(data, today), packageExpiry_(packageExpiry)
{
    packageExpiry_.validateEntry(data.entryDate);
}

std::optional<QDate> SealedPackagedItem::managementDueDate() const
{
    return packageExpiry_.dueDate();
}

