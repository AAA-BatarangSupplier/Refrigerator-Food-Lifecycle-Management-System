#include "reminder_manager.h"
#include <algorithm>
#include <stdexcept>

std::vector<DueBatch> ReminderManager::pending(const Refrigerator& fridge, QDate today)
{
    if (!today.isValid()) throw std::invalid_argument("检查日期无效");
    std::vector<DueBatch> tasks;
    for (const auto& id : fridge.search()) {
        const auto due = fridge.at(id).nextCheckDate();
        if (due && *due <= today) tasks.push_back({id, *due});
    }
    std::sort(tasks.begin(), tasks.end());
    return tasks;
}

QDate ReminderManager::complete(Refrigerator& fridge, const DueBatch& task, QDate today)
{
    // 按原应检查日核对，防止旧按钮误完成下一期。
    const auto& item = fridge.at(task.id);
    if (item.nextCheckDate() != task.due || task.due > today)
        throw std::invalid_argument("检查计划已变更或本期已完成，请刷新清单");
    fridge.completeCheck(task.id, today);
    return item.nextCheckDate().value();
}
