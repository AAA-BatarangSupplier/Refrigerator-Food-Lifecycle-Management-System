#include "reminder_center_page.h"
#include "priority_engine.h"
#include "reminder_manager.h"
#include "custom_period_item.h"
#include "homemade_cooked_item.h"
#include "opened_packaged_item.h"
#include "sealed_packaged_item.h"
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QTabWidget>
#include <QTreeWidget>
#include <QVBoxLayout>

namespace {
const QStringList titles{"待核查处理", "优先消耗", "周期检查"};
QString iso(QDate day) { return day.toString(Qt::ISODate); }

QString packaging(const PackageExpiry& package)
{
    if (auto life = std::get_if<ShelfLife>(&package.source())) {
        const QStringList units{"天", "月", "年"};
        return QString("生产日 %1 + %2 %3，包装到期日 %4")
            .arg(iso(life->productionDate)).arg(life->value)
            .arg(units.at(static_cast<int>(life->unit)), iso(package.dueDate()));
    }
    return "包装标注到期日 " + iso(package.dueDate());
}
}

ReminderCenterPage::ReminderCenterPage(DataManager& manager, QWidget* parent)
    : QWidget(parent), manager_(manager)
{
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(22,18,22,16);
    layout->setSpacing(12);
    info_ = new QLabel;
    layout->addWidget(info_);
    tabs_ = new QTabWidget;
    tabs_->setObjectName("reminderLists");
    layout->addWidget(tabs_);
    for (int i = 0; i < 3; ++i) {
        auto* table = tables_[i] = new QTreeWidget;
        table->setObjectName(QStringList{"overdueList","priorityList","checkList"}.at(i));
        table->setRootIsDecorated(false);
        table->setAlternatingRowColors(true);
        table->setSelectionMode(QAbstractItemView::SingleSelection);
        table->setHeaderLabels(i == 2
            ? QStringList{"食材名称","库存","检查内容","应检查日","状态","操作"}
            : QStringList{"食材名称","库存","入库日期","管理日期","状态","操作"});
        table->header()->setDefaultAlignment(Qt::AlignCenter);
        table->header()->setStretchLastSection(false);
        table->header()->setSectionResizeMode(QHeaderView::Stretch);
        table->header()->setMinimumSectionSize(98);
        table->setStyleSheet("QTreeWidget { background:white; border:none; alternate-background-color:#f6faf9; }"
                             "QTreeWidget::item { height:44px; }");
        tabs_->addTab(table, titles[i]);
        connect(table, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem* row, int) {
            if (row->data(0, Qt::UserRole).isValid())
                details(row->data(0, Qt::UserRole).toString());
        });
    }
    feedback_ = new QLabel;
    feedback_->setTextFormat(Qt::PlainText);
    feedback_->setWordWrap(true);
    layout->addWidget(feedback_);
    connect(tabs_, &QTabWidget::currentChanged, feedback_, &QLabel::clear);
}

void ReminderCenterPage::showList(int index)
{
    tabs_->setCurrentIndex(index);
}

int ReminderCenterPage::refresh(QDate today)
{
    const auto& state = manager_.state();
    const auto dates = PriorityEngine::build(state.fridge, today, state.expiryWarningDays);
    const auto checks = ReminderManager::pending(state.fridge, today);
    info_->setText(QString("%1    临期阈值 %2 天    ·    双击食材查看日期依据和批次信息")
                   .arg(iso(today)).arg(state.expiryWarningDays));
    display(0, dates.overdue, today);
    display(1, dates.priority, today);
    display(2, checks, today);
    return static_cast<int>(dates.overdue.size() + dates.priority.size() + checks.size());
}

void ReminderCenterPage::display(int index, const std::vector<DueBatch>& rows, QDate today)
{
    auto* table = tables_[index];
    counts_.at(index) = static_cast<int>(rows.size());
    table->clear();
    tabs_->setTabText(index, QString("%1（%2）").arg(titles[index]).arg(rows.size()));
    if (rows.empty()) {
        auto* empty = new QTreeWidgetItem(table, QStringList{"暂无" + titles[index] + "任务"});
        empty->setFirstColumnSpanned(true);
        empty->setTextAlignment(0, Qt::AlignCenter);
        empty->setFlags(Qt::NoItemFlags);
        return;
    }
    for (const auto& task : rows) {
        const auto& item = manager_.state().fridge.at(task.id);
        const auto& data = item.data();
        const auto days = today.daysTo(task.due);
        QString status;
        if (index == 2)
            status = days == 0 ? "今日待检查" : QString("已延迟 %1 天").arg(-days);
        else if (days < 0) status = QString("已超期 %1 天").arg(-days);
        else status = days == 0 ? "今日到期" : QString("剩余 %1 天").arg(days);
        const auto description = index == 2 ? data.reminderPlan->content : iso(data.entryDate);
        auto* row = new QTreeWidgetItem(table, QStringList{
            data.name, QString::number(data.quantity, 'g', 15) + " " + data.unit,
            description, iso(task.due), status, ""});
        row->setData(0, Qt::UserRole, task.id);
        row->setToolTip(0, data.name + "\n批次 " + task.id);
        row->setToolTip(2, description);
        row->setForeground(4, QColor(days < 0 ? "#ad392d" : days == 0 ? "#985211" : "#007565"));
        auto* action = new QPushButton(index == 2 ? "完成检查" : "查看依据");
        action->setObjectName(index == 2 ? "finish" : "details");
        for (int col = 0; col < 5; ++col) row->setTextAlignment(col, Qt::AlignCenter);
        auto* cell = new QWidget;
        auto* holder = new QVBoxLayout(cell);
        holder->setContentsMargins(6,5,6,5);
        holder->addWidget(action);
        table->setItemWidget(row, 5, cell);
        connect(action, &QPushButton::clicked, this, [this, task, index] {
            if (index == 2) complete(task);
            else details(task.id);
        });
    }
}

void ReminderCenterPage::complete(DueBatch task)
{
    try {
        QDate next;
        const auto today = QDate::currentDate();
        manager_.update([&](InventoryState& state) {
            next = ReminderManager::complete(state.fridge, task, today);
        });
        emit inventoryChanged();
        feedback_->setStyleSheet("color:#007565;");
        feedback_->setText("已完成检查，下次检查日 " + iso(next));
    } catch (const std::exception& ex) {
        emit inventoryChanged();
        feedback_->setStyleSheet("color:#ad392d;");
        feedback_->setText("未完成检查：" + QString::fromUtf8(ex.what()));
    }
}

void ReminderCenterPage::details(const QString& id)
{
    try {
        const auto& item = manager_.state().fridge.at(id);
        const auto& data = item.data();
        QStringList lines{data.name, "批次 " + id, "入库日期 " + iso(data.entryDate), item.managementDescription()};
        if (auto custom = dynamic_cast<const CustomPeriodItem*>(&item))
            lines << QString("储存 %1 天").arg(custom->storageDays());
        if (auto cooked = dynamic_cast<const HomemadeCookedItem*>(&item))
            lines << QString("制作日 %1 + %2 天").arg(iso(cooked->madeDate())).arg(cooked->storageDays());
        if (auto sealed = dynamic_cast<const SealedPackagedItem*>(&item))
            lines << packaging(sealed->packageExpiry());
        if (auto opened = dynamic_cast<const OpenedPackagedItem*>(&item))
            lines << packaging(opened->packageExpiry())
                  << QString("开封日 %1 + %2 天，开封后期限 %3").arg(iso(opened->openedDate()))
                     .arg(opened->openedDays()).arg(iso(opened->openedDate().addDays(opened->openedDays())));
        if (auto due = item.managementDueDate()) lines << "管理日期 " + iso(*due);
        if (auto check = item.nextCheckDate()) {
            const auto& plan = *data.reminderPlan;
            lines << "检查内容 " + plan.content
                  << QString("检查基准日 %1 + %2 天，应检查日 %3")
                     .arg(iso(plan.lastCompletedDate.value_or(data.entryDate))).arg(plan.intervalDays).arg(iso(*check));
        }
        QMessageBox box(this);
        box.setWindowTitle("批次与日期依据");
        box.setTextFormat(Qt::PlainText);
        box.setText(lines.join("\n"));
        box.exec();
    } catch (const std::exception& ex) {
        QMessageBox::warning(this, "无法查看批次", QString::fromUtf8(ex.what()));
    }
}
