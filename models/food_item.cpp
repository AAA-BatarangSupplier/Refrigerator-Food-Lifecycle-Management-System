#include "food_item.h"
#include "date_rules.h"
#include <cmath>

FoodItem::FoodItem(const FoodData& data, QDate today) : data_(data)
{
    if (data.id.trimmed().isEmpty() || data.name.trimmed().isEmpty() || data.unit.trimmed().isEmpty())
        throw std::invalid_argument("批次 ID、食材名称和单位不能为空");
    if (!std::isfinite(data.quantity) || data.quantity <= 0)
        throw std::invalid_argument("数量必须为有限正数");
    if (DateRules::checked(data.entryDate) > DateRules::checked(today))
        throw std::invalid_argument("入库日不能晚于今天");

    if (data.reminderPlan) {
        const auto& plan = *data.reminderPlan;
        if (plan.content.trimmed().isEmpty())
            throw std::invalid_argument("检查内容不能为空");
        const auto base = plan.lastCompletedDate.value_or(data.entryDate);
        if (base < data.entryDate || base > today)
            throw std::invalid_argument("上次检查日须在入库日至今天之间");
        DateRules::afterDays(base, plan.intervalDays);
    }
}

std::optional<QDate> FoodItem::nextCheckDate() const
{
    const auto& plan = data_.reminderPlan;
    if (!plan || !plan->enabled)
        return std::nullopt;
    return DateRules::afterDays(plan->lastCompletedDate.value_or(data_.entryDate), plan->intervalDays);
}

void FoodItem::completeCheck(QDate completed)
{
    const auto due = nextCheckDate();
    if (!due || DateRules::checked(completed) < *due)
        throw std::invalid_argument("没有可完成的到期检查或完成日无效");
    DateRules::afterDays(completed, data_.reminderPlan->intervalDays);
    data_.reminderPlan->lastCompletedDate = completed;
}

