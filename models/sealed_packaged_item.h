#pragma once
#include "food_item.h"
#include "package_expiry.h"

class SealedPackagedItem final : public FoodItem {
public:
    explicit SealedPackagedItem(const FoodData& data, PackageExpiry packageExpiry, QDate today = QDate::currentDate());
    ManagementType managementType() const override { return ManagementType::SealedPackaged; }
    std::optional<QDate> managementDueDate() const override;
    QString managementDescription() const override { return QStringLiteral("按包装到期日管理"); }
    const PackageExpiry& packageExpiry() const { return packageExpiry_; }

private:
    PackageExpiry packageExpiry_;
};

