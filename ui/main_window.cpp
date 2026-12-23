#include "theme.h"
#include "inventory_overview.h"
#include "reminder_center_page.h"
#include <QMenu>
#include <QLocale>
#include "dialogs/tag_manager_dialog.h"
#include <QComboBox>
#include <QSignalBlocker>
#include <algorithm>
#include <QApplication>
#include <QTimer>
#include "dialogs/delete_dialog.h"
#include "dialogs/open_package_dialog.h"
#include "main_window.h"
#include "dialogs/food_form_dialog.h"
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

void MainWindow::resizeEvent(QResizeEvent* event)
{
    QMainWindow::resizeEvent(event);
    if (overview_) overview_->setVisible(height() >= 580);
}

void MainWindow::setupUI()
{
    setStyleSheet(Theme::style());
    statusBar()->setToolTip(manager_.filePath());
    setWindowIcon(Theme::icon(Theme::Fridge));
    auto* mast = new QFrame;
    mast->setObjectName("mast");
    auto* top = new QHBoxLayout(mast);
    top->setContentsMargins(22,11,22,11);
    top->setSpacing(12);
    auto* logo = new QLabel;
    logo->setPixmap(Theme::icon(Theme::Fridge, QColor("#88edd0")).pixmap(30,30));
    auto* brand = new QLabel("冰箱食材管理");
    brand->setObjectName("brand");
    auto* date = new QLabel;
    date->setObjectName("today");
    auto* config = new QPushButton(Theme::icon(Theme::Settings, Qt::white), " 设置");
    config->setObjectName("settings");
    auto* settings = new QMenu(config);
    config->setMenu(settings);
    top->addWidget(logo);
    top->addWidget(brand);
    top->addStretch();
    top->addWidget(date);
    top->addSpacing(8);
    top->addWidget(config);
    setMenuWidget(mast);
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
    auto* manageTags = settings->addAction("标签管理");
    manageTags->setObjectName("manageTags");

    auto* pages = new QTabWidget(this);
    pages->setObjectName("sections");
    setCentralWidget(pages);
    auto* inventory = new QWidget;
    pages->addTab(inventory, "我的冰箱");
    auto* layout = new QVBoxLayout(inventory);
    layout->setContentsMargins(22, 22, 22, 22);
    layout->setSpacing(16);
    auto* overview = overview_ = new InventoryOverview;
    layout->addWidget(overview);
    auto* tools = new QHBoxLayout;
    layout->addLayout(tools);
    auto* search = new QLineEdit;
    search->setPlaceholderText("搜索食材名称");
    search->setClearButtonEnabled(true);
    tools->addWidget(search, 1);
    auto* add = new QPushButton("添加食材");
    add->setObjectName("addFood");
    auto* edit = new QPushButton("编辑");
    edit->setObjectName("editFood");
    tools->addWidget(add);
    tools->addWidget(edit);
    auto* open = new QPushButton("开封");
    open->setObjectName("openFood");
    auto* remove = new QPushButton("删除");
    remove->setObjectName("deleteFood");
    tools->addWidget(open);
    tools->addWidget(remove);
    search->setObjectName("foodSearch");
    search->addAction(Theme::icon(Theme::Search), QLineEdit::LeadingPosition);
    add->setIcon(Theme::icon(Theme::Plus, Qt::white));
    edit->setIcon(Theme::icon(Theme::Edit));
    remove->setIcon(Theme::icon(Theme::Delete, QColor("#ac3b37")));
    auto* filters = new QHBoxLayout;
    layout->addLayout(filters);
    auto* category = new QComboBox;
    category->setObjectName("categoryFilter");
    category->addItems({"全部类别","自定义期限","包装未拆封","包装已拆封","自制熟食","定期提醒"});
    auto* tag = new QComboBox;
    tag->setObjectName("tagFilter");
    tag->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    tag->setMinimumContentsLength(10);
    auto* reset = new QPushButton("清空筛选");
    reset->setObjectName("clearFilters");
    auto* countLabel = new QLabel;
    filters->addWidget(new QLabel("管理类别"));
    filters->addWidget(category);
    filters->addSpacing(10);
    filters->addWidget(new QLabel("标签"));
    filters->addWidget(tag);
    filters->addWidget(reset);
    filters->addStretch();
    filters->addWidget(countLabel);

    auto* table = new QTableWidget(0, 7);
    table->setHorizontalHeaderLabels({"食材名称", "数量", "单位", "管理类别", "管理日期", "下次检查日", "标签"});
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);

    for (int col : {1,2,5}) table->horizontalHeader()->setSectionResizeMode(col,QHeaderView::Fixed);
    table->horizontalHeader()->setMinimumSectionSize(62);
    table->setColumnWidth(1,70);
    table->setColumnWidth(2,62);
    table->setColumnWidth(5,168);
    table->verticalHeader()->setDefaultSectionSize(52);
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
    auto selectedId = [table]() -> QString {
        const auto rows = table->selectionModel()->selectedRows();
        if (rows.isEmpty() || table->isRowHidden(rows.first().row())) return {};
        return rows.first().data(Qt::UserRole).toString();
    };
    auto selectionChanged = [edit, open, remove, selectedId, table] {
        const bool selected = !selectedId().isEmpty();
        edit->setEnabled(selected);
        remove->setEnabled(selected);
        open->setVisible(selected && table->selectionModel()->selectedRows().first()
            .data(Qt::UserRole + 1).toBool());
    };
    connect(table, &QTableWidget::itemSelectionChanged, this, selectionChanged);
    auto* reminders = new ReminderCenterPage(manager_);
    pages->addTab(reminders, "提醒中心");
    pages->setTabIcon(0, Theme::icon(Theme::Fridge));
    pages->setTabIcon(1, Theme::icon(Theme::Bell));
    connect(overview, &InventoryOverview::navigate, this, [pages,reminders,reset](int index) {
        if (index < 0) reset->click();
        else {
            pages->setCurrentWidget(reminders);
            reminders->showList(index);
        }
    });
    auto reload = [this, overview, date, table, empty, search, selectionChanged, reminders, pages,
                   category, tag, reset, countLabel]
                  (const QString& focusId) {
        const auto& tags = manager_.state().tags;
        if (!tag->count() || tag->property("definitions") != QVariant::fromValue(tags)) {
            const QSignalBlocker pause(tag);
            const auto oldId = tag->currentData().toString();
            const bool untagged = tag->currentIndex() == 1;
            tag->clear();
            tag->addItems({"全部标签", "未贴标签"});
            auto ids = tags.keys();
            std::sort(ids.begin(), ids.end(), [&](const QString& a, const QString& b) {
                return QString::localeAwareCompare(tags.value(a), tags.value(b)) < 0;
            });
            for (const auto& id : ids) tag->addItem(tags.value(id), id);
            tag->setCurrentIndex(untagged ? 1 : std::max(0, tag->findData(oldId)));
            tag->setProperty("definitions", QVariant::fromValue(tags));
        }
        std::optional<ManagementType> type;
        if (category->currentIndex() > 0)
            type = static_cast<ManagementType>(category->currentIndex() - 1);
        const bool filtered = type || tag->currentIndex() > 0 || !search->text().trimmed().isEmpty();
        reset->setEnabled(filtered);
        const auto today = QDate::currentDate();
        date->setText(QLocale(QLocale::Chinese).toString(today, "yyyy年M月d日  dddd"));
        const auto count = reminders->refresh(today);
        overview->updateCounts(static_cast<int>(manager_.state().fridge.size()), reminders->listCount(1),
                               reminders->listCount(0), reminders->listCount(2));
        pages->setTabText(1, QString("提醒中心（%1）").arg(count));
        table->setRowCount(0);
        const auto& fridge = manager_.state().fridge;
        const QStringList categories{"自定义期限", "包装未拆封", "包装已拆封", "自制熟食", "定期提醒"};
        auto displayDate = [](std::optional<QDate> date) {
            return date ? date->toString(Qt::ISODate) : QStringLiteral("—");
        };
        int selected = -1;
        for (const auto& id : fridge.search(search->text(), type, tag->currentData().toString())) {
            const auto& item = fridge.at(id);
            const auto& data = item.data();
            if (tag->currentIndex() == 1 && !data.tags.isEmpty()) continue;
            QStringList labels;
            for (const auto& key : data.tags) labels.append(tags.value(key));
            const int row = table->rowCount();
            table->insertRow(row);
            const QStringList cells{data.name, QString::number(data.quantity, 'g', 15), data.unit,
                                    categories.at(static_cast<int>(item.managementType())),
                                    displayDate(item.managementDueDate()), displayDate(item.nextCheckDate()), labels.isEmpty() ? QStringLiteral("—") : labels.join("、")};
            for (int col = 0; col < cells.size(); ++col)
            {
                auto* cell = new QTableWidgetItem(cells.at(col));
                cell->setTextAlignment(Qt::AlignCenter);
                cell->setToolTip(cells.at(col));
                table->setItem(row, col, cell);
            }
            table->item(row, 0)->setData(Qt::UserRole, id);
            table->item(row, 0)->setData(Qt::UserRole + 1, item.managementType() == ManagementType::SealedPackaged);
            table->item(row, 6)->setToolTip(cells.at(6));
            const auto status = AlertManager::classify(item.managementDueDate(), today, manager_.state().expiryWarningDays);
            if (status == DateStatus::Overdue || status == DateStatus::Today || status == DateStatus::Soon) {
                auto* cell = table->item(row, 4);
                cell->setForeground(QColor(status == DateStatus::Overdue ? "#ad392d" : "#985211"));
                const auto hint = status == DateStatus::Overdue ? "待核查" : status == DateStatus::Today ? "今日到期" : "临期";
                cell->setText(cell->text() + "\n" + hint);
                cell->setToolTip(status == DateStatus::Overdue ? "待核查处理" :
                                 status == DateStatus::Today ? "今日到期" : "优先消耗");
            }
            if (auto check = item.nextCheckDate(); check && *check <= today) {
                auto* cell = table->item(row, 5);
                cell->setText(cell->text() + " 待检查");
                cell->setToolTip(cell->text());
                cell->setForeground(QColor("#985211"));
            }
            if (id == focusId) selected = row;
        }
        empty->setVisible(table->rowCount() == 0);
        empty->setText(filtered ? "没有匹配的食材，请调整筛选条件" : "冰箱里还没有食材\n\n点击「添加食材」记录第一批库存");
        countLabel->setText(QString("显示 %1 / %2 批").arg(table->rowCount()).arg(fridge.size()));
        if (selected >= 0) table->selectRow(selected);
        selectionChanged();
        statusBar()->showMessage(QString("本地库存  ·  共 %1 批，显示 %2 批    |    双击食材查看或编辑    ·    临期阈值 %3 天")
            .arg(fridge.size()).arg(table->rowCount()).arg(manager_.state().expiryWarningDays));
    };
    reload({});
    connect(search, &QLineEdit::textChanged, this, [reload, selectedId]{ reload(selectedId()); });
    auto showForm = [this, reload](const QString& id) {
        try {
            FoodFormDialog dialog(manager_, id, this);
            connect(&dialog, &FoodFormDialog::saved, this, reload);
            dialog.exec();
        } catch (const std::exception& ex) {
            QMessageBox::warning(this, "无法打开表单", QString::fromUtf8(ex.what()));
        }
    };
    connect(add, &QPushButton::clicked, this, [showForm]{ showForm({}); });
    auto editSelected = [selectedId, showForm] {
        const auto id = selectedId();
        if (!id.isEmpty()) showForm(id);
    };
    connect(edit, &QPushButton::clicked, this, editSelected);
    connect(table, &QTableWidget::cellDoubleClicked, this, editSelected);
    auto operate = [this, selectedId, reload](bool opening) {
        const auto id = selectedId();
        if (id.isEmpty()) return;
        try {
            std::unique_ptr<BatchDialog> dialog;
            if (opening) dialog = std::make_unique<OpenPackageDialog>(manager_, id, this);
            else dialog = std::make_unique<DeleteDialog>(manager_, id, this);
            if (dialog->exec() == QDialog::Accepted) {
                reload(dialog->resultId());
                statusBar()->showMessage(opening ? "开封已保存" : "删除已保存", 3000);
            }
        } catch (const std::exception& ex) {
            QMessageBox::warning(this, "无法操作该批次", QString::fromUtf8(ex.what()));
        }
    };
    connect(open, &QPushButton::clicked, this, [operate]{ operate(true); });
    connect(remove, &QPushButton::clicked, this, [operate]{ operate(false); });

    auto refreshAll = [reload, selectedId] { reload(selectedId()); };
    connect(category, &QComboBox::currentIndexChanged, this, refreshAll);
    connect(tag, &QComboBox::currentIndexChanged, this, refreshAll);
    connect(reset, &QPushButton::clicked, this, [category, tag, search, refreshAll] {
        const QSignalBlocker a(category), b(tag), c(search);
        category->setCurrentIndex(0);
        tag->setCurrentIndex(0);
        search->clear();
        refreshAll();
    });
    connect(manageTags, &QAction::triggered, this, [this, refreshAll] {
        TagManagerDialog dialog(manager_, this);
        connect(&dialog, &TagManagerDialog::tagsChanged, this, refreshAll);
        dialog.exec();
    });
    connect(reminders, &ReminderCenterPage::inventoryChanged, this, refreshAll);
    connect(pages, &QTabWidget::currentChanged, this, refreshAll);
    connect(threshold, &QAction::triggered, this, refreshAll);
    auto* timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, [refreshAll, last = QDate::currentDate()]() mutable {
        const auto today = QDate::currentDate();
        if (last != today) {
            last = today;
            refreshAll();
        }
    });
    timer->start(1000);
    connect(qApp, &QGuiApplication::applicationStateChanged, this, [refreshAll](Qt::ApplicationState state) {
        if (state == Qt::ApplicationActive) refreshAll();
    });

}
