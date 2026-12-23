#include "main_window.h"
#include <data_manager.h>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <limits>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QPushButton>
#include <QStatusBar>
#include <QTableWidget>
#include <QTabWidget>
#include <QVBoxLayout>

MainWindow::MainWindow(DataManager& manager, QWidget* parent) : QMainWindow(parent), manager_(manager)
{
    setWindowTitle("冰箱食材生命周期管理系统");
    resize(1100, 700);
    setMinimumSize(800, 480);
    setupUI();
}

void MainWindow::setupUI()
{
    auto* settings = menuBar()->addMenu("设置");
    auto* threshold = settings->addAction("临期阈值设置");
    connect(threshold, &QAction::triggered, this, [this] {
        bool accepted = false;
        const int days = QInputDialog::getInt(this, "临期阈值设置", "提前多少天提醒（0 表示仅当天）",
            manager_.state().expiryWarningDays, 0, std::numeric_limits<int>::max(), 1, &accepted);
        if (!accepted)
            return;
        for (;;) {
            try {
                manager_.update([days](InventoryState& state) { state.expiryWarningDays = days; });
                statusBar()->showMessage(QString("已保存临期阈值 %1 天  ·  %2").arg(days).arg(manager_.filePath()));
                return;
            } catch (const std::exception& ex) {
                if (QMessageBox::warning(this, "设置未保存",
                        manager_.filePath() + "\n" + QString::fromUtf8(ex.what()),
                        QMessageBox::Retry | QMessageBox::Cancel) != QMessageBox::Retry)
                    return;
            }
        }
    });
    settings->addAction("标签管理")->setEnabled(false);

    auto* pages = new QTabWidget(this);
    setCentralWidget(pages);
    auto* inventory = new QWidget;
    pages->addTab(inventory, "我的冰箱");
    auto* layout = new QVBoxLayout(inventory);
    layout->setContentsMargins(22, 22, 22, 22);
    layout->setSpacing(16);
    auto* tools = new QHBoxLayout;
    layout->addLayout(tools);
    auto* search = new QLineEdit;
    search->setPlaceholderText("搜索食材名称");
    search->setClearButtonEnabled(true);
    tools->addWidget(search, 1);
    for (const auto* name : {"添加食材", "编辑", "开封", "删除"}) {
        auto* button = new QPushButton(name);
        button->setEnabled(false);
        tools->addWidget(button);
    }

    auto* table = new QTableWidget(0, 6);
    table->setHorizontalHeaderLabels({"食材名称", "数量", "单位", "管理类别", "管理日期", "下次检查日"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table->verticalHeader()->hide();
    table->setSelectionBehavior(QAbstractItemView::SelectRows);
    table->setSelectionMode(QAbstractItemView::SingleSelection);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->setShowGrid(false);
    table->setAlternatingRowColors(true);
    layout->addWidget(table);
    auto* empty = new QLabel("暂无库存记录", table->viewport());
    empty->setAlignment(Qt::AlignCenter);
    empty->setAttribute(Qt::WA_TransparentForMouseEvents);
    auto* overlay = new QVBoxLayout(table->viewport());
    overlay->addWidget(empty);
    const auto& fridge = manager_.state().fridge;
    const QStringList categories{"自定义期限", "包装未拆封", "包装已拆封", "自制熟食", "定期提醒"};
    auto displayDate = [](std::optional<QDate> date) {
        return date ? date->toString(Qt::ISODate) : QStringLiteral("—");
    };
    for (const auto& id : fridge.search()) {
        const auto& item = fridge.at(id);
        const auto& data = item.data();
        const int row = table->rowCount();
        table->insertRow(row);
        const QStringList cells{data.name, QString::number(data.quantity, 'g', 15), data.unit,
                                categories.at(static_cast<int>(item.managementType())),
                                displayDate(item.managementDueDate()), displayDate(item.nextCheckDate())};
        for (int col = 0; col < cells.size(); ++col)
            table->setItem(row, col, new QTableWidgetItem(cells.at(col)));
        table->item(row, 0)->setData(Qt::UserRole, id);
    }
    empty->setVisible(table->rowCount() == 0);
    connect(search, &QLineEdit::textChanged, table, [table, empty](const QString& query) {
        int matches = 0;
        for (int row = 0; row < table->rowCount(); ++row) {
            auto* item = table->item(row, 0);
            bool hit = item && item->text().contains(query.trimmed(), Qt::CaseInsensitive);
            table->setRowHidden(row, !hit);
            if (hit) ++matches;
        }
        empty->setVisible(matches == 0);
        empty->setText(query.trimmed().isEmpty() ? "暂无库存记录" : "没有匹配的食材");
    });

    auto* reminders = new QWidget;
    pages->addTab(reminders, "提醒中心");
    auto* reminderLayout = new QVBoxLayout(reminders);
    reminderLayout->setContentsMargins(22, 22, 22, 22);
    auto* lists = new QTabWidget;
    reminderLayout->addWidget(lists);
    for (const auto* title : {"待核查处理", "优先消耗", "周期检查"}) {
        auto* message = new QLabel("暂无提醒任务");
        message->setAlignment(Qt::AlignCenter);
        lists->addTab(message, title);
    }
    statusBar()->showMessage(QString("库存 %1 批  ·  %2").arg(table->rowCount()).arg(manager_.filePath()));
    setStyleSheet(R"(
        QWidget { font: 10pt "Microsoft YaHei UI"; color: #203c39; background: #f3f7f6; }
        QTabWidget::pane, QTableWidget { background: white; border: 1px solid #dae6e3; }
        QTabBar::tab { padding: 12px 24px; border-bottom: 3px solid transparent; }
        QTabBar::tab:selected { color: #007565; border-bottom-color: #008675; background: white; }
        QLineEdit, QPushButton { background: white; border: 1px solid #ceded9; border-radius: 5px; padding: 8px 14px; }
        QLineEdit:focus { border-color: #008675; }
        QPushButton:disabled, QMenu::item:disabled { color: #879693; }
        QHeaderView::section { background: #e4f1ee; padding: 10px; border: none; }
        QLabel { color: #607975; background: transparent; }
    )");
}

