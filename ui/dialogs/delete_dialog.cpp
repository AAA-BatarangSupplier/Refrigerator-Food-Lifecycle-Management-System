#include "delete_dialog.h"
#include <QPushButton>

DeleteDialog::DeleteDialog(DataManager& manager, const QString& id, QWidget* parent)
    : BatchDialog(manager, id, "删除食材", "删除", parent)
{
    confirm_->setStyleSheet("QPushButton#confirm:enabled { background:#ad392d; border-color:#ad392d; color:white; }");
    confirm_->setProperty("destructive", true);
    refresh();
}

QString DeleteDialog::preview(double rest)
{
    if (rest == 0) {
        confirm_->setText("确认整批删除");
        return "将移除整个批次及其检查计划，无法撤销。\n历史名称仍会保留。";
    }
    confirm_->setText("确认扣减");
    return QString("删除后剩余 %1 %2，原批次日期及检查计划不变。")
        .arg(QString::number(rest, 'g', 15), batch_.unit);
}

QString DeleteDialog::apply(Refrigerator& fridge, double amount)
{
    const bool whole = Refrigerator::remainderAfter(batch_.quantity, amount) == 0;
    fridge.remove(batch_.id, amount);
    return whole ? QString{} : batch_.id;
}
