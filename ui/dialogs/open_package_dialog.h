#pragma once
#include "batch_dialog.h"

class QDateEdit;
class QSpinBox;
class QCheckBox;

class OpenPackageDialog final : public BatchDialog {
public:
    OpenPackageDialog(DataManager& manager, const QString& id, QWidget* parent = nullptr);

private:
    QString preview(double rest) override;
    QString apply(Refrigerator& fridge, double amount) override;
    std::optional<ReminderPlan> newPlan(bool split) const;
    QDateEdit* date_;
    QSpinBox *days_, *interval_;
    QCheckBox* plan_;
    QLineEdit* content_;
};
