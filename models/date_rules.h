#pragma once
#include <QDate>
#include <stdexcept>

namespace DateRules {
inline QDate checked(QDate date)
{
    // JSON 使用四位年份。
    if (!date.isValid() || date.year() < 1 || date.year() > 9999)
        throw std::invalid_argument("日期无效或超出保存范围");
    return date;
}

inline QDate afterDays(QDate start, int days)
{
    if (days <= 0)
        throw std::invalid_argument("天数必须为正整数");
    return checked(checked(start).addDays(days));
}
}

