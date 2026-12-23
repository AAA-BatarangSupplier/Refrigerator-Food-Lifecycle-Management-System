#include "package_expiry.h"
#include "date_rules.h"

PackageExpiry::PackageExpiry(Source source) : source_(source)
{
    const auto due = dueDate();
    if (auto made = productionDate(); made && DateRules::checked(*made) > due)
        throw std::invalid_argument("生产日不能晚于包装到期日");
}

std::optional<QDate> PackageExpiry::productionDate() const
{
    if (auto life = std::get_if<ShelfLife>(&source_))
        return life->productionDate;
    return std::get<PrintedDate>(source_).productionDate;
}

QDate PackageExpiry::dueDate() const
{
    if (auto printed = std::get_if<PrintedDate>(&source_))
        return DateRules::checked(printed->packageDueDate);

    const auto& life = std::get<ShelfLife>(source_);
    const auto start = DateRules::checked(life.productionDate);
    if (life.value <= 0)
        throw std::invalid_argument("保质期必须为正整数");
    switch (life.unit) {
    case ShelfLifeUnit::Day: return DateRules::afterDays(start, life.value);
    case ShelfLifeUnit::Month:
        if (life.value <= 120000)
            return DateRules::checked(start.addMonths(life.value));
        break;
    case ShelfLifeUnit::Year:
        if (life.value <= 9999)
            return DateRules::checked(start.addYears(life.value));
        break;
    }
    throw std::invalid_argument("保质期超出范围或单位无效");
}

void PackageExpiry::validateEntry(QDate entry) const
{
    if (auto made = productionDate(); made && *made > entry)
        throw std::invalid_argument("生产日不能晚于入库日");
}

