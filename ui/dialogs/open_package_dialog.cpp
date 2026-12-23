#include "open_package_dialog.h"
#include "sealed_packaged_item.h"
#include "opened_packaged_item.h"
#include <stdexcept>
#include <QCheckBox>
#include <QDateEdit>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <limits>

OpenPackageDialog::OpenPackageDialog(DataManager& manager, const QString& id, QWidget* parent)
    : BatchDialog(manager, id, "开封食材", "开封", parent)
{
    if (manager.state().fridge.at(id).managementType() != ManagementType::SealedPackaged)
        throw std::invalid_argument("只能开封未拆封的包装食材");
    date_ = new QDateEdit(QDate::currentDate());
    date_->setDateRange(batch_.entryDate, QDate::currentDate());
    date_->setDisplayFormat("yyyy-MM-dd");
    date_->setCalendarPopup(true);
    form_->addRow("开封日期", date_);
    days_ = new QSpinBox;
    days_->setObjectName("openedDays");
    days_->setRange(0, std::numeric_limits<int>::max());
    days_->setSpecialValueText("请填写");
    form_->addRow("开封后天数", days_);
    plan_ = new QCheckBox("为拆出的批次单独设置检查计划");
    form_->addRow("", plan_);
    content_ = new QLineEdit;
    content_->setPlaceholderText("例如 检查开封牛奶");
    interval_ = new QSpinBox;
    interval_->setRange(1, std::numeric_limits<int>::max());
    form_->addRow("检查内容", content_);
    form_->addRow("间隔天数", interval_);
    connect(date_, &QDateEdit::dateChanged, this, &OpenPackageDialog::refresh);
    connect(days_, &QSpinBox::valueChanged, this, &OpenPackageDialog::refresh);
    connect(plan_, &QCheckBox::toggled, this, &OpenPackageDialog::refresh);
    connect(content_, &QLineEdit::textChanged, this, &OpenPackageDialog::refresh);
    connect(interval_, &QSpinBox::valueChanged, this, &OpenPackageDialog::refresh);
    refresh();
}

std::optional<ReminderPlan> OpenPackageDialog::newPlan(bool split) const
{
    if (!split || !plan_->isChecked()) return std::nullopt;
    return ReminderPlan{content_->text().trimmed(), interval_->value()};
}

QString OpenPackageDialog::preview(double rest)
{
    const bool split = rest > 0;
    form_->setRowVisible(plan_, split);
    form_->setRowVisible(content_, split && plan_->isChecked());
    form_->setRowVisible(interval_, split && plan_->isChecked());
    confirm_->setText(split ? "确认部分开封" : "确认全部开封");
    if (days_->value() == 0) throw std::invalid_argument("请填写开封后的保存天数");
    const auto& sealed = dynamic_cast<const SealedPackagedItem&>(manager_.state().fridge.at(batch_.id));
    auto data = batch_;
    if (split) data.reminderPlan = newPlan(true);
    const OpenedPackagedItem opened(data, sealed.packageExpiry(), date_->date(), days_->value());
    const auto due = opened.managementDueDate().value();
    const auto printed = sealed.packageExpiry().dueDate();
    auto message = split
        ? QString("仍未开封 %1 %2，原检查计划随余量保留。").arg(QString::number(rest, 'g', 15), batch_.unit)
        : QStringLiteral("整批开封，保留原批次编号及检查计划。");
    message += QString("\n包装到期 %1    开封后期限 %2\n管理日期 %3")
        .arg(printed.toString(Qt::ISODate), date_->date().addDays(days_->value()).toString(Qt::ISODate),
             due.toString(Qt::ISODate));
    if (due < QDate::currentDate()) message += "（已过期，请核查）";
    if (auto check = opened.nextCheckDate())
        message += "\n下次检查 " + check->toString(Qt::ISODate);
    return message;
}

QString OpenPackageDialog::apply(Refrigerator& fridge, double amount)
{
    const bool split = Refrigerator::remainderAfter(batch_.quantity, amount) > 0;
    return fridge.openPackage(batch_.id, amount, date_->date(), days_->value(),
                              QDate::currentDate(), newPlan(split));
}
