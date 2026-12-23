#pragma once
#include "data_manager.h"
#include <QDialog>

class QFormLayout;
class QLabel;
class QLineEdit;
class QPushButton;

class BatchDialog : public QDialog {
public:
    QString resultId() const { return resultId_; }

protected:
    BatchDialog(DataManager& manager, const QString& id, const QString& title,
                const QString& action, QWidget* parent);
    void refresh();
    virtual QString preview(double rest) = 0;
    virtual QString apply(Refrigerator& fridge, double amount) = 0;

    DataManager& manager_;
    const FoodData batch_;
    QFormLayout* form_;
    QPushButton* confirm_;

private:
    void submit();
    QLineEdit* quantity_;
    QLabel* summary_;
    QString resultId_;
};
