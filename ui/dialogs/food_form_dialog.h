#pragma once
#include "data_manager.h"
#include <QDialog>

class QCheckBox;
class QComboBox;
class QDateEdit;
class QFormLayout;
class QLabel;
class QLineEdit;
class QMenu;
class QPushButton;
class QSpinBox;
class QStringListModel;
class QPlainTextEdit;

class FoodFormDialog : public QDialog {
    Q_OBJECT
public:
    explicit FoodFormDialog(DataManager& manager, QString id = {}, QWidget* parent = nullptr);

signals:
    void saved(const QString& id);

private:
    void reset();
    void populate(const FoodItem& item);
    void refresh();
    void submit(bool keepAdding);
    void updateTags();
    void addTag(const QString& id, const QString& name, bool checked);
    Refrigerator::Item buildItem(QString* detail = nullptr) const;

    DataManager& manager_;
    QString id_;
    QFormLayout* form_;
    QLineEdit *name_, *quantity_, *content_;
    QPlainTextEdit* notes_;
    QStringListModel* history_;
    QComboBox *unit_, *type_, *source_, *lifeUnit_;
    QDateEdit *entry_, *production_, *printed_, *opened_, *made_;
    QSpinBox *storageDays_, *life_, *openedDays_, *interval_;
    QCheckBox *productionKnown_, *plan_;
    QMenu* tags_;
    QPushButton *tagButton_, *save_, *more_;
    QLabel* preview_;
    bool filling_ = true;
};
