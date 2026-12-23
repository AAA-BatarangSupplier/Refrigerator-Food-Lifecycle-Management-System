#pragma once
#include "food_item.h"
#include "package_expiry.h"

class OpenedPackagedItem final : public FoodItem {
public:
    explicit OpenedPackagedItem(const FoodData& data, PackageExpiry packageExpiry, QDate openedDate, int openedDays, QDate today = QDate::currentDate());
    ManagementType managementType() const override { return ManagementType::OpenedPackaged; }
    std::optional<QDate> managementDueDate() const override;
    QString managementDescription() const override { return QStringLiteral("包装到期日与开封后期限取较早日"); }
    const PackageExpiry& packageExpiry() const { return packageExpiry_; }
    QDate openedDate() const { return openedDate_; }
    int openedDays() const { return openedDays_; }

private:
    PackageExpiry packageExpiry_;
    QDate openedDate_;
    int openedDays_;
};

