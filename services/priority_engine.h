#pragma once
#include "alert_manager.h"
#include "refrigerator.h"

struct DateLists {
    std::vector<DueBatch> overdue;
    std::vector<DueBatch> priority;
};

class PriorityEngine {
public:
    static DateLists build(const Refrigerator& fridge, QDate today, int warningDays);
};
