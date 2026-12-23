#pragma once
#include "food_item.h"

class CustomPeriodItem final : public FoodItem {
public:
    explicit CustomPeriodItem(const FoodData& data, int storageDays, QDate today = QDate::currentDate());
    ManagementType managementType() const override { return ManagementType::CustomPeriod; }
    std::optional<QDate> managementDueDate() const override;
    QString managementDescription() const override { return QStringLiteral("入库日加储存天数"); }
    int storageDays() const { return storageDays_; }

private:
    int storageDays_;
};

