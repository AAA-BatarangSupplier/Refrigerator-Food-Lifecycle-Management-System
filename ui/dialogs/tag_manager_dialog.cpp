#include "tag_manager_dialog.h"
#include "tag_manager.h"
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QTreeWidget>
#include <QVBoxLayout>

TagManagerDialog::TagManagerDialog(DataManager& manager, QWidget* parent)
    : QDialog(parent), manager_(manager)
{
    setWindowTitle("标签管理");
    resize(500, 430);
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 18, 20, 18);
    layout->setSpacing(12);
    layout->addWidget(new QLabel("输入名称新建标签，或选中已有标签进行修改。"));
    list_ = new QTreeWidget;
    list_->setObjectName("tagList");
    list_->setRootIsDecorated(false);
    list_->setHeaderLabels({"标签名称", "关联批次数"});
    list_->header()->setDefaultAlignment(Qt::AlignCenter);
    list_->header()->setSectionResizeMode(QHeaderView::Stretch);
    list_->setStyleSheet("QTreeWidget { background:white; border:1px solid #dae6e3; }"
                         "QTreeWidget::item { height:34px; }");
    layout->addWidget(list_);
    name_ = new QLineEdit;
    name_->setObjectName("tagName");
    name_->setPlaceholderText("输入标签名称");
    name_->setClearButtonEnabled(true);
    layout->addWidget(name_);
    message_ = new QLabel;
    message_->setTextFormat(Qt::PlainText);
    message_->setWordWrap(true);
    layout->addWidget(message_);
    auto* buttons = new QHBoxLayout;
    layout->addLayout(buttons);
    auto add = [buttons](QString title, QString key) {
        auto* button = new QPushButton(title);
        button->setObjectName(key);
        button->setAutoDefault(false);
        buttons->addWidget(button);
        return button;
    };
    auto* create = add("新建", "createTag");
    create->setStyleSheet("background:#007565;color:white");
    auto* rename = add("重命名", "renameTag");
    auto* remove = add("删除", "removeTag");
    buttons->addStretch();
    auto* close = add("关闭", "closeTags");
    connect(close, &QPushButton::clicked, this, &QDialog::accept);
    connect(create, &QPushButton::clicked, this, [this]{ submit(Operation::Create); });
    connect(rename, &QPushButton::clicked, this, [this]{ submit(Operation::Rename); });
    connect(remove, &QPushButton::clicked, this, [this]{ submit(Operation::Remove); });
    connect(list_, &QTreeWidget::itemSelectionChanged, this, [this, rename, remove] {
        const auto rows = list_->selectedItems();
        rename->setEnabled(!rows.isEmpty());
        remove->setEnabled(!rows.isEmpty());
        name_->setText(rows.isEmpty() ? QString{} : rows.first()->text(0));
        message_->clear();
    });
    rename->setEnabled(false);
    remove->setEnabled(false);
    refresh();
    name_->setFocus();
}

void TagManagerDialog::refresh(const QString& selected)
{
    list_->clear();
    name_->clear();
    const auto& state = manager_.state();
    QMap<QString, int> counts;
    for (const auto& id : state.fridge.search())
        for (const auto& tag : state.fridge.at(id).data().tags)
            ++counts[tag];
    for (auto it = state.tags.cbegin(); it != state.tags.cend(); ++it) {
        auto* row = new QTreeWidgetItem(list_, {it.value(), QString::number(counts.value(it.key()))});
        row->setTextAlignment(0, Qt::AlignCenter);
        row->setTextAlignment(1, Qt::AlignCenter);
        row->setData(0, Qt::UserRole, it.key());
        if (it.key() == selected) list_->setCurrentItem(row);
    }
    list_->sortItems(0, Qt::AscendingOrder);
}

void TagManagerDialog::submit(Operation op)
{
    const auto rows = list_->selectedItems();
    if (op != Operation::Create && rows.isEmpty()) return;
    QString id = rows.isEmpty() ? QString{} : rows.first()->data(0, Qt::UserRole).toString();
    if (op == Operation::Remove) {
        QMessageBox box(QMessageBox::Warning, "删除标签", {}, QMessageBox::Yes | QMessageBox::Cancel, this);
        box.setTextFormat(Qt::PlainText);
        box.setText(QString("删除“%1”将解除 %2 个批次的标签关联。食材和检查计划会保留。")
                    .arg(rows.first()->text(0), rows.first()->text(1)));
        box.setDefaultButton(QMessageBox::Cancel);
        if (box.exec() != QMessageBox::Yes) return;
    }
    try {
        manager_.update([&](InventoryState& state) {
            switch (op) {
            case Operation::Create: id = TagManager::create(state, name_->text()); break;
            case Operation::Rename: TagManager::rename(state, id, name_->text()); break;
            case Operation::Remove: TagManager::remove(state, id); break;
            }
        });
        refresh(id);
        message_->setStyleSheet("color:#007565");
        message_->setText(op == Operation::Remove ? "已删除标签，库存保持不变。" : "标签已保存。");
        emit tagsChanged();
    } catch (const std::exception& ex) {
        message_->setStyleSheet("color:#ad392d");
        message_->setText("未保存：" + QString::fromUtf8(ex.what()));
    }
}
