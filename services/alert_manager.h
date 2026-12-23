#pragma once
#include <QDate>
#include <optional>

enum class DateStatus { NoExpiry, Overdue, Today, Soon, Normal };

struct DueBatch {
    QString id;
    QDate due;
    bool operator<(const DueBatch& other) const
    {
        return due == other.due ? id < other.id : due < other.due;
    }
};

class AlertManager {
public:
    static DateStatus classify(std::optional<QDate> due, QDate today, int warningDays);
};
