#pragma once
#include "alert_manager.h"
#include "refrigerator.h"

class ReminderManager {
public:
    static std::vector<DueBatch> pending(const Refrigerator& fridge, QDate today);
    static QDate complete(Refrigerator& fridge, const DueBatch& task, QDate today);
};
