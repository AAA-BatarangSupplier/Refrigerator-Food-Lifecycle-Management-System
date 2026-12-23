#include "alert_manager.h"
#include <stdexcept>

DateStatus AlertManager::classify(std::optional<QDate> due, QDate today, int warningDays)
{
    if (warningDays < 0 || !today.isValid() || (due && !due->isValid()))
        throw std::invalid_argument("日期无效或临期阈值为负数");
    if (!due) return DateStatus::NoExpiry;
    const auto days = today.daysTo(*due);
    if (days < 0) return DateStatus::Overdue;
    if (days == 0) return DateStatus::Today;
    return days <= warningDays ? DateStatus::Soon : DateStatus::Normal;
}
