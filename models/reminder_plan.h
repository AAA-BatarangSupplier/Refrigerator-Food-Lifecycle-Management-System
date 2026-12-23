#pragma once
#include <QDate>
#include <QString>
#include <optional>

struct ReminderPlan {
    QString content;
    int intervalDays;
    bool enabled = true;
    std::optional<QDate> lastCompletedDate;
};

