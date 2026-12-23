#pragma once
#include "batch_dialog.h"

class DeleteDialog final : public BatchDialog {
public:
    DeleteDialog(DataManager& manager, const QString& id, QWidget* parent = nullptr);

private:
    QString preview(double rest) override;
    QString apply(Refrigerator& fridge, double amount) override;
};
