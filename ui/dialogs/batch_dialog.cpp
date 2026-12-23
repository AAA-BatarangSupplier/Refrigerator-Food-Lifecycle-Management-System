#include "batch_dialog.h"
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QPushButton>
#include <QVBoxLayout>

BatchDialog::BatchDialog(DataManager& manager, const QString& id, const QString& title,
                         const QString& action, QWidget* parent)
    : QDialog(parent), manager_(manager), batch_(manager.state().fridge.at(id).data())
{
    setWindowTitle(title);
    setMinimumWidth(460);
    setStyleSheet(R"(
        QDialog, QLabel, QCheckBox { background: white; }
        QLabel#heading { font-size: 18px; font-weight: bold; }
        QDateEdit, QSpinBox { background:white; border:1px solid #ceded9; padding:6px; }
        QPushButton#confirm:enabled { background:#007565; color:white; }
    )");
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(22,20,22,20);
    layout->setSpacing(12);
    auto* heading = new QLabel(batch_.name);
    heading->setTextFormat(Qt::PlainText);
    heading->setWordWrap(true);
    heading->setObjectName("heading");
    layout->addWidget(heading);
    const auto stock = QString::number(batch_.quantity, 'g', QLocale::FloatingPointShortest);
    auto* info = new QLabel(QString("批次 %1\n入库 %2    当前库存 %3 %4")
        .arg(id, batch_.entryDate.toString(Qt::ISODate), stock, batch_.unit));
    info->setTextFormat(Qt::PlainText);
    info->setWordWrap(true);
    layout->addWidget(info);
    form_ = new QFormLayout;
    form_->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form_->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    form_->setHorizontalSpacing(16);
    layout->addLayout(form_);
    quantity_ = new QLineEdit(stock);
    quantity_->setObjectName("amount");
    quantity_->selectAll();
    auto* all = new QPushButton("全部");
    all->setAutoDefault(false);
    auto* row = new QHBoxLayout;
    row->setSpacing(8);
    row->addWidget(quantity_);
    row->addWidget(all);
    form_->addRow(action + "数量", row);
    connect(all, &QPushButton::clicked, this, [this, stock]{ quantity_->setText(stock); });
    summary_ = new QLabel;
    summary_->setObjectName("summary");
    summary_->setWordWrap(true);
    summary_->setTextFormat(Qt::PlainText);
    summary_->setMinimumHeight(54);
    layout->addWidget(summary_);
    auto* buttons = new QHBoxLayout;
    auto* cancel = new QPushButton("取消");
    cancel->setDefault(true);
    confirm_ = new QPushButton("确认" + action);
    confirm_->setObjectName("confirm");
    confirm_->setAutoDefault(false);
    buttons->addStretch();
    buttons->addWidget(cancel);
    buttons->addWidget(confirm_);
    layout->addLayout(buttons);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(quantity_, &QLineEdit::textChanged, this, &BatchDialog::refresh);
    connect(confirm_, &QPushButton::clicked, this, &BatchDialog::submit);
}

void BatchDialog::refresh()
{
    try {
        const auto rest = Refrigerator::remainderAfter(batch_.quantity, quantity_->text().toDouble());
        summary_->setText(preview(rest));
        summary_->setStyleSheet(confirm_->property("destructive").toBool()
            ? "color:#9c3028;background:#fff0ed;padding:10px"
            : "color:#006755;background:#e5f5ee;padding:10px");
        confirm_->setEnabled(true);
    } catch (const std::exception& e) {
        summary_->setStyleSheet("color:#9c3028;background:#fff0ed;padding:10px");
        summary_->setText(QString::fromUtf8(e.what()));
        confirm_->setEnabled(false);
    }
    adjustSize();
}

void BatchDialog::submit()
{
    confirm_->setEnabled(false);
    try {
        manager_.update([&](InventoryState& state) {
            resultId_ = apply(state.fridge, quantity_->text().toDouble());
        });
        accept();
    } catch (const std::exception& e) {
        summary_->setStyleSheet("color:#9c3028;background:#fff0ed;padding:10px");
        summary_->setText("未保存，请重试。\n" + QString::fromUtf8(e.what()));
        confirm_->setEnabled(true);
        adjustSize();
    }
}
