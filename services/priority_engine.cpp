#include "priority_engine.h"
#include <algorithm>
#include <stdexcept>

DateLists PriorityEngine::build(const Refrigerator& fridge, QDate today, int warningDays)
{
    if (!today.isValid() || warningDays < 0)
        throw std::invalid_argument("日期或临期阈值无效");
    DateLists result;
    for (const auto& id : fridge.search()) {
        const auto due = fridge.at(id).managementDueDate();
        switch (AlertManager::classify(due, today, warningDays)) {
        case DateStatus::Overdue: result.overdue.push_back({id, *due}); break;
        case DateStatus::Today:
        case DateStatus::Soon: result.priority.push_back({id, *due}); break;
        default: break;
        }
    }
    std::sort(result.overdue.begin(), result.overdue.end());
    std::sort(result.priority.begin(), result.priority.end());
    return result;
}
