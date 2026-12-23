#pragma once
#include "food_item.h"

class HomemadeCookedItem final : public FoodItem {
public:
    explicit HomemadeCookedItem(const FoodData& data, QDate madeDate, int storageDays, QDate today = QDate::currentDate());
    ManagementType managementType() const override { return ManagementType::HomemadeCooked; }
    std::optional<QDate> managementDueDate() const override;
    QString managementDescription() const override { return QStringLiteral("制作日加保存天数"); }
    QDate madeDate() const { return madeDate_; }
    int storageDays() const { return storageDays_; }

private:
    QDate madeDate_;
    int storageDays_;
};

