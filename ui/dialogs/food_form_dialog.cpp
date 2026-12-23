#include "food_form_dialog.h"
#include "tag_manager.h"
#include "custom_period_item.h"
#include "homemade_cooked_item.h"
#include "opened_packaged_item.h"
#include "periodic_reminder_item.h"
#include "sealed_packaged_item.h"
#include "date_rules.h"
#include <QCheckBox>
#include <QComboBox>
#include <QCompleter>
#include <QDateEdit>
#include <QFormLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScreen>
#include <QSpinBox>
#include <QStringListModel>
#include <QVBoxLayout>
#include <limits>
#include <QLocale>

FoodFormDialog::FoodFormDialog(DataManager& manager, QString id, QWidget* parent)
    : QDialog(parent), manager_(manager), id_(id)
{
    setWindowTitle(id.isEmpty() ? "添加食材" : "编辑食材");
    resize(580, qMin(680, screen()->availableGeometry().height() - 70));
    setStyleSheet(R"(
        QDialog, QScrollArea, QWidget#fields { background: white; border: none; }
        QLabel, QCheckBox { background: transparent; color: #284941; }
        QComboBox, QDateEdit, QSpinBox, QPlainTextEdit {
            background: white; padding: 5px; border: 1px solid #ceded9; border-radius: 5px;
        }
        QPushButton:hover { border-color: #008675; }
        QPushButton#save { color: white; background: #007565; border-color: #007565; }
    )");
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(18, 14, 18, 16);
    auto* heading = new QLabel(id.isEmpty() ? "添加食材" : "编辑食材");
    heading->setObjectName("heading");
    outer->addWidget(heading);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    auto* fields = new QWidget;
    fields->setObjectName("fields");
    scroll->setWidget(fields);
    outer->addWidget(scroll);
    form_ = new QFormLayout(fields);
    form_->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
    form_->setVerticalSpacing(9);
    form_->setHorizontalSpacing(16);
    form_->setLabelAlignment(Qt::AlignLeft | Qt::AlignVCenter);

    auto date = [](const char* key) {
        auto* widget = new QDateEdit;
        widget->setObjectName(key);
        widget->setCalendarPopup(true);
        widget->setDisplayFormat("yyyy-MM-dd");
        widget->setDateRange(QDate(1,1,1), QDate(9999,12,31));
        return widget;
    };
    auto days = [](const char* key) {
        auto* widget = new QSpinBox;
        widget->setObjectName(key);
        widget->setRange(0, std::numeric_limits<int>::max());
        widget->setSpecialValueText("请填写");
        return widget;
    };
    auto pair = [fields](QWidget* left, QWidget* right) {
        auto* row = new QWidget(fields);
        auto* layout = new QHBoxLayout(row);
        layout->setContentsMargins(0,0,0,0);
        layout->addWidget(left, 1);
        layout->addWidget(right);
        return row;
    };
    name_ = new QLineEdit;
    name_->setObjectName("name");
    name_->setPlaceholderText("例如 牛奶");
    history_ = new QStringListModel(this);
    auto* completer = new QCompleter(history_, this);
    completer->setCaseSensitivity(Qt::CaseInsensitive);
    completer->setFilterMode(Qt::MatchContains);
    name_->setCompleter(completer);
    form_->addRow("食材名称", name_);
    entry_ = date("entry");
    form_->addRow("入库日期", entry_);
    quantity_ = new QLineEdit;
    quantity_->setObjectName("quantity");
    unit_ = new QComboBox;
    unit_->setObjectName("unit");
    unit_->addItems({"个","瓶","袋","盒","克","千克","毫升","升","碗","份"});
    unit_->setPlaceholderText("选择单位");
    form_->addRow("数量与单位", pair(quantity_, unit_));
    type_ = new QComboBox;
    type_->setObjectName("type");
    type_->setPlaceholderText("请选择管理类别");
    type_->addItems({"自定义期限","包装未拆封","包装已拆封","自制熟食","定期提醒"});
    auto* help = new QPushButton("如何选择");
    form_->addRow("管理类别", pair(type_, help));
    connect(help, &QPushButton::clicked, this, [this] {
        QMessageBox::information(this, "如何选择管理类别",
            "自定义期限：蔬果，从入库日计算。\n包装未拆封：整盒牛奶，按包装到期日管理。\n"
            "包装已拆封：开过的牛奶，取两个期限中较早的一天。\n自制熟食：剩菜，从制作日计算。\n"
            "定期提醒：需要定期检查的食材，不设管理日期。");
    });

    made_ = date("made");
    storageDays_ = days("storageDays");
    form_->addRow("制作日期", made_);
    form_->addRow("保存天数", storageDays_);
    source_ = new QComboBox;
    source_->setObjectName("source");
    source_->addItems({"直接填写包装到期日","生产日期 + 保质期"});
    form_->addRow("日期来源", source_);
    printed_ = date("printed");
    form_->addRow("包装到期日", printed_);
    productionKnown_ = new QCheckBox("同时记录生产日期");
    form_->addRow("", productionKnown_);
    production_ = date("production");
    form_->addRow("生产日期", production_);
    life_ = days("life");
    lifeUnit_ = new QComboBox;
    lifeUnit_->setObjectName("lifeUnit");
    lifeUnit_->addItems({"天","月","年"});
    form_->addRow("保质期", pair(life_, lifeUnit_));
    opened_ = date("opened");
    openedDays_ = days("openedDays");
    form_->addRow("开封日期", opened_);
    form_->addRow("开封后天数", openedDays_);
    plan_ = new QCheckBox("启用周期检查");
    plan_->setObjectName("plan");
    form_->addRow("", plan_);
    content_ = new QLineEdit;
    content_->setObjectName("content");
    content_->setPlaceholderText("例如 检查是否变质");
    interval_ = days("interval");
    form_->addRow("检查内容", content_);
    form_->addRow("间隔天数", interval_);

    tagButton_ = new QPushButton;
    tags_ = new QMenu(tagButton_);
    tagButton_->setMenu(tags_);
    auto* create = new QPushButton("新建标签");
    form_->addRow("标签", pair(tagButton_, create));
    connect(create, &QPushButton::clicked, this, [this] {
        auto name = QInputDialog::getText(this, "新建标签", "标签名称").trimmed();
        if (name.isEmpty()) return;
        for (auto* action : tags_->actions()) {
            if (action->text().trimmed().compare(name, Qt::CaseInsensitive) == 0) {
                action->setChecked(true);
                return;
            }
        }
        addTag(QUuid::createUuid().toString(QUuid::WithoutBraces), name, true);
        updateTags();
    });
    notes_ = new QPlainTextEdit;
    notes_->setObjectName("notes");
    notes_->setFixedHeight(66);
    form_->addRow("备注", notes_);
    preview_ = new QLabel;
    preview_->setObjectName("preview");
    preview_->setWordWrap(true);
    preview_->setTextFormat(Qt::PlainText);
    outer->addWidget(preview_);
    auto* actions = new QHBoxLayout;
    outer->addLayout(actions);
    auto* cancel = new QPushButton("取消");
    save_ = new QPushButton(id.isEmpty() ? "保存" : "保存更改");
    save_->setObjectName("save");
    more_ = new QPushButton("保存并继续添加");
    more_->setObjectName("more");
    more_->setVisible(id.isEmpty());
    actions->addWidget(cancel);
    actions->addStretch();
    actions->addWidget(more_);
    actions->addWidget(save_);
    for (auto* button : findChildren<QPushButton*>())
        button->setAutoDefault(false);
    save_->setDefault(true);
    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(save_, &QPushButton::clicked, this, [this]{ submit(false); });
    connect(more_, &QPushButton::clicked, this, [this]{ submit(true); });
    for (auto* box : fields->findChildren<QComboBox*>())
        connect(box, &QComboBox::currentIndexChanged, this, &FoodFormDialog::refresh);
    for (auto* box : fields->findChildren<QSpinBox*>())
        connect(box, &QSpinBox::valueChanged, this, &FoodFormDialog::refresh);
    for (auto* box : fields->findChildren<QDateEdit*>())
        connect(box, &QDateEdit::dateChanged, this, &FoodFormDialog::refresh);
    for (auto* box : {name_, quantity_, content_})
        connect(box, &QLineEdit::textChanged, this, &FoodFormDialog::refresh);
    for (auto* box : {plan_, productionKnown_})
        connect(box, &QCheckBox::toggled, this, &FoodFormDialog::refresh);
    reset();
}

void FoodFormDialog::addTag(const QString& id, const QString& name, bool checked)
{
    auto* action = tags_->addAction(name);
    action->setData(id);
    action->setCheckable(true);
    action->setChecked(checked);
    connect(action, &QAction::toggled, this, &FoodFormDialog::updateTags);
}

void FoodFormDialog::updateTags()
{
    QStringList selected;
    for (auto* action : tags_->actions())
        if (action->isChecked()) selected.append(action->text());
    tagButton_->setText(selected.isEmpty() ? "选择标签" : selected.join("、"));
    tagButton_->setToolTip(selected.join("、"));
    tagButton_->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
}

void FoodFormDialog::reset()
{
    filling_ = true;
    history_->setStringList(manager_.state().fridge.knownFoodNames());
    name_->clear();
    quantity_->setText("1");
    unit_->setCurrentIndex(-1);
    type_->setCurrentIndex(-1);
    source_->setCurrentIndex(0);
    lifeUnit_->setCurrentIndex(0);
    for (auto* box : {entry_, production_, printed_, opened_, made_})
        box->setDate(QDate::currentDate());
    for (auto* box : {storageDays_, life_, openedDays_, interval_})
        box->setValue(0);
    productionKnown_->setChecked(false);
    plan_->setChecked(false);
    content_->clear();
    notes_->clear();
    tags_->clear();
    const auto& state = manager_.state();
    for (auto it = state.tags.cbegin(); it != state.tags.cend(); ++it)
        addTag(it.key(), it.value(), false);
    if (!id_.isEmpty()) populate(state.fridge.at(id_));
    updateTags();
    filling_ = false;
    refresh();
    name_->setFocus();
    name_->selectAll();
}

void FoodFormDialog::populate(const FoodItem& item)
{
    const auto& data = item.data();
    name_->setText(data.name);
    quantity_->setText(QString::number(data.quantity, 'g', QLocale::FloatingPointShortest));
    if (unit_->findText(data.unit) < 0) unit_->addItem(data.unit);
    unit_->setCurrentText(data.unit);
    entry_->setDate(data.entryDate);
    type_->setCurrentIndex(static_cast<int>(item.managementType()));
    notes_->setPlainText(data.notes);
    for (auto* action : tags_->actions())
        action->setChecked(data.tags.contains(action->data().toString()));
    if (const auto& plan = data.reminderPlan) {
        plan_->setChecked(plan->enabled);
        content_->setText(plan->content);
        interval_->setValue(plan->intervalDays);
    }
    auto package = [this](const PackageExpiry& expiry) {
        if (auto production = expiry.productionDate()) {
            productionKnown_->setChecked(true);
            production_->setDate(*production);
        }
        printed_->setDate(expiry.dueDate());
        if (auto life = std::get_if<ShelfLife>(&expiry.source())) {
            source_->setCurrentIndex(1);
            life_->setValue(life->value);
            lifeUnit_->setCurrentIndex(static_cast<int>(life->unit));
        }
    };
    if (auto custom = dynamic_cast<const CustomPeriodItem*>(&item))
        storageDays_->setValue(custom->storageDays());
    if (auto cooked = dynamic_cast<const HomemadeCookedItem*>(&item)) {
        made_->setDate(cooked->madeDate());
        storageDays_->setValue(cooked->storageDays());
    }
    if (auto sealed = dynamic_cast<const SealedPackagedItem*>(&item))
        package(sealed->packageExpiry());
    if (auto opened = dynamic_cast<const OpenedPackagedItem*>(&item)) {
        package(opened->packageExpiry());
        opened_->setDate(opened->openedDate());
        openedDays_->setValue(opened->openedDays());
    }
}

Refrigerator::Item FoodFormDialog::buildItem(QString* detail) const
{
    const auto today = QDate::currentDate();
    FoodData data{name_->text().trimmed(), entry_->date(), quantity_->text().toDouble(), unit_->currentText()};
    const auto type = static_cast<ManagementType>(type_->currentIndex());
    if (data.name.isEmpty()) throw std::invalid_argument("请输入食材名称");
    if (data.quantity <= 0) throw std::invalid_argument("数量应为正数，例如 0.5");
    if (unit_->currentIndex() < 0) throw std::invalid_argument("请选择数量单位");
    if (type_->currentIndex() < 0) throw std::invalid_argument("请选择管理类别");
    if (!id_.isEmpty()) {
        const auto& old = manager_.state().fridge.at(id_);
        if (old.managementType() == ManagementType::SealedPackaged && type == ManagementType::OpenedPackaged)
            throw std::invalid_argument("请通过库存中的开封操作指定开封数量");
        data.id = id_;
        data.reminderPlan = old.data().reminderPlan;
    }
    data.notes = notes_->toPlainText();
    for (auto* action : tags_->actions())
        if (action->isChecked()) data.tags.append(action->data().toString());
    if (type == ManagementType::PeriodicReminder || plan_->isChecked()) {
        if (interval_->value() < 1) throw std::invalid_argument("检查间隔至少为 1 天");
        if (!data.reminderPlan) data.reminderPlan.emplace();
        data.reminderPlan->enabled = true;
        data.reminderPlan->intervalDays = interval_->value();
        data.reminderPlan->content = content_->text().trimmed();
    } else if (data.reminderPlan) {
        data.reminderPlan->enabled = false;
    }
    switch (type) {
    case ManagementType::CustomPeriod:
        return std::make_unique<CustomPeriodItem>(data, storageDays_->value(), today);
    case ManagementType::HomemadeCooked:
        return std::make_unique<HomemadeCookedItem>(data, made_->date(), storageDays_->value(), today);
    case ManagementType::PeriodicReminder:
        return std::make_unique<PeriodicReminderItem>(data, today);
    case ManagementType::SealedPackaged:
    case ManagementType::OpenedPackaged: {
        PrintedDate printed{printed_->date(), std::nullopt};
        if (productionKnown_->isChecked()) printed.productionDate = production_->date();
        const auto expiry = source_->currentIndex() == 0 ? PackageExpiry(printed)
            : PackageExpiry(ShelfLife{production_->date(), life_->value(),
                                       static_cast<ShelfLifeUnit>(lifeUnit_->currentIndex())});
        if (type == ManagementType::SealedPackaged)
            return std::make_unique<SealedPackagedItem>(data, expiry, today);
        if (detail) {
            const auto after = DateRules::afterDays(opened_->date(), openedDays_->value());
            *detail = QString("包装到期 %1    开封后期限 %2\n")
                .arg(expiry.dueDate().toString(Qt::ISODate), after.toString(Qt::ISODate));
        }
        return std::make_unique<OpenedPackagedItem>(data, expiry, opened_->date(), openedDays_->value(), today);
    }
    }
    throw std::invalid_argument("管理类别无效");
}

void FoodFormDialog::refresh()
{
    if (filling_) return;
    const auto type = static_cast<ManagementType>(type_->currentIndex());
    const bool opened = type == ManagementType::OpenedPackaged;
    const bool packaged = opened || type == ManagementType::SealedPackaged;
    const bool duration = source_->currentIndex() == 1;
    const bool cooked = type == ManagementType::HomemadeCooked;
    const bool required = type == ManagementType::PeriodicReminder;
    form_->setRowVisible(made_, cooked);
    form_->setRowVisible(storageDays_, cooked || type == ManagementType::CustomPeriod);
    form_->setRowVisible(source_, packaged);
    form_->setRowVisible(printed_, packaged && !duration);
    form_->setRowVisible(productionKnown_, packaged && !duration);
    form_->setRowVisible(production_, packaged && (duration || productionKnown_->isChecked()));
    form_->setRowVisible(life_->parentWidget(), packaged && duration);
    form_->setRowVisible(opened_, opened);
    form_->setRowVisible(openedDays_, opened);
    form_->setRowVisible(plan_, !required);
    form_->setRowVisible(interval_, required || plan_->isChecked());
    form_->setRowVisible(content_, required || plan_->isChecked());
    try {
        QString message;
        const auto item = buildItem(&message);
        const auto due = item->managementDueDate();
        if (due) message += "管理日期 " + due->toString(Qt::ISODate);
        if (auto check = item->nextCheckDate())
            message += "    下次检查 " + check->toString(Qt::ISODate);
        const bool past = due && *due < QDate::currentDate();
        if (past) message += "    已过期，将进入待核查处理";
        preview_->setStyleSheet(past ? "color:#9d4912;padding:8px;background:#fff4e6"
                                    : "color:#006755;padding:8px;background:#e5f5ee");
        preview_->setText(message.trimmed());
    } catch (const std::exception& ex) {
        preview_->setStyleSheet("color:#854515;padding:8px;background:#fff6eb");
        preview_->setText(QString::fromUtf8(ex.what()));
    }
}

void FoodFormDialog::submit(bool keepAdding)
{
    save_->setEnabled(false);
    more_->setEnabled(false);
    QString savedId;
    try {
        auto item = buildItem();
        savedId = item->data().id;
        manager_.update([&](InventoryState& state) {
            for (auto* action : tags_->actions())
                if (action->isChecked() && !state.tags.contains(action->data().toString()))
                    TagManager::create(state, action->text(), action->data().toString());
            if (id_.isEmpty()) state.fridge.add(std::move(item));
            else state.fridge.edit(id_, std::move(item));
        });
    } catch (const std::exception& ex) {
        preview_->setStyleSheet("color:#9c3028;padding:8px;background:#fff0ed");
        preview_->setText("未保存：" + QString::fromUtf8(ex.what()));
        save_->setEnabled(true);
        more_->setEnabled(true);
        return;
    }
    emit saved(savedId);
    if (!keepAdding) {
        accept();
        return;
    }
    reset();
    preview_->setText("已保存上一批，请输入下一项食材名称");
    save_->setEnabled(true);
    more_->setEnabled(true);
}
