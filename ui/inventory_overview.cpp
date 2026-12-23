#include "inventory_overview.h"
#include "theme.h"
#include <QLabel>
#include <QPushButton>
#include <QHBoxLayout>

InventoryOverview::InventoryOverview(QWidget* parent) : QWidget(parent)
{
    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(0,0,0,0);
    row->setSpacing(12);
    struct Metric { QString label, ink, tint; Theme::Symbol icon; int list; };
    const Metric metrics[] = {
        {"库存批次","#00765f","#def3ea",Theme::Box,-1},
        {"优先消耗","#a85d0b","#fff0d8",Theme::Clock,1},
        {"待核查处理","#bd403e","#fce8e4",Theme::Alert,0},
        {"周期检查","#3865a1","#e4efff",Theme::Check,2}
    };
    for (int i=0; i<4; ++i) {
        const auto m = metrics[i];
        auto* tile = new QPushButton;
        tile->setProperty("metric",true);
        tile->setObjectName(QString("overview%1").arg(i));
        tile->setCursor(Qt::PointingHandCursor);
        tile->setMinimumHeight(80);
        tile->setToolTip(i ? "查看" + m.label : "显示全部库存");
        auto* inner = new QHBoxLayout(tile);
        inner->setContentsMargins(16,8,14,8);
        inner->setSpacing(12);
        auto* symbol = new QLabel;
        symbol->setFixedSize(40,40);
        symbol->setAlignment(Qt::AlignCenter);
        symbol->setStyleSheet("border-radius:12px;background:" + m.tint);
        symbol->setPixmap(Theme::icon(m.icon,QColor(m.ink)).pixmap(24,24));
        inner->addWidget(symbol);
        auto* stack = new QVBoxLayout;
        stack->setSpacing(0);
        auto* label = new QLabel(m.label);
        label->setObjectName("muted");
        values_[i] = new QLabel;
        values_[i]->setObjectName("metricValue");
        values_[i]->setStyleSheet("color:" + m.ink);
        stack->addWidget(label);
        stack->addWidget(values_[i]);
        inner->addLayout(stack,1);
        for (auto* child : tile->findChildren<QLabel*>())
            child->setAttribute(Qt::WA_TransparentForMouseEvents);
        tile->setAccessibleName(m.label);
        connect(tile, &QPushButton::clicked, this, [this,m]{ emit navigate(m.list); });
        row->addWidget(tile,1);
    }
}

void InventoryOverview::updateCounts(int total, int priority, int overdue, int checks)
{
    const int counts[] = {total,priority,overdue,checks};
    for (int i=0; i<4; ++i) {
        values_[i]->setText(QString::number(counts[i]));
        values_[i]->parentWidget()->setAccessibleDescription(values_[i]->text());
    }
}
