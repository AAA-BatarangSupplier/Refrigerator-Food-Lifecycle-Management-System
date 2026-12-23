#include "theme.h"
#include <QPainter>
#include <QApplication>
#include <QPalette>

// 弹出的日历、补全列表等独立窗口也需要浅色调色板。
void Theme::applyLightPalette()
{
    auto colors = QApplication::palette();
    colors.setColor(QPalette::Base, Qt::white);
    colors.setColor(QPalette::AlternateBase, Qt::white);
    colors.setColor(QPalette::Window, Qt::white);
    colors.setColor(QPalette::Button, Qt::white);
    for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText}) {
        colors.setColor(role, QColor("#203d38"));
        colors.setColor(QPalette::Disabled, role, QColor("#84958f"));
    }
    colors.setColor(QPalette::PlaceholderText, QColor("#637b75"));
    colors.setColor(QPalette::Highlight, QColor("#00765f"));
    colors.setColor(QPalette::HighlightedText, Qt::white);
    QApplication::setPalette(colors);
}

QIcon Theme::icon(Symbol symbol, QColor color)
{
    QPixmap pix(96,96);
    pix.fill(Qt::transparent);
    QPainter p(&pix);
    p.setRenderHint(QPainter::Antialiasing);
    p.scale(4,4);
    p.setPen(QPen(color, 1.8, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin));
    auto line = [&](int x, int y, int a, int b){ p.drawLine(x,y,a,b); };
    switch (symbol) {
    case Fridge:
        p.drawRoundedRect(QRectF(5,2,14,19),3,3);
        line(5,10,19,10); line(9,6,9,7); line(9,13,9,16);
        line(8,21,8,22); line(16,21,16,22);
        break;
    case Bell:
        p.drawArc(6,4,12,12,0,180*16);
        line(6,10,6,14); line(18,10,18,14); line(6,14,4,17);
        line(18,14,20,17); line(4,17,20,17); line(12,2,12,4);
        p.drawArc(10,18,4,4,200*16,140*16);
        break;
    case Clock:
        p.drawEllipse(3,3,18,18); line(12,7,12,12); line(12,12,16,14); break;
    case Alert:
        p.drawPolygon(QPolygon{{12,3},{22,20},{2,20}});
        line(12,9,12,13); p.drawPoint(12,16); break;
    case Check:
        p.drawRoundedRect(4,4,16,17,3,3); line(8,2,8,6); line(16,2,16,6);
        line(4,9,20,9); line(9,15,11,17); line(11,17,15,13); break;
    case Plus: line(5,12,19,12); line(12,5,12,19); break;
    case Edit:
        p.drawPolygon(QPolygon{{4,20},{5,15},{17,3},{21,7},{9,19}});
        line(14,6,18,10); break;
    case Delete:
        line(3,6,21,6); line(9,3,15,3); line(6,6,7,21); line(17,21,18,6);
        line(7,21,17,21); line(10,10,10,17); line(14,10,14,17); break;
    case Settings:
        for (int y : {6,12,18}) {
            int x = y == 12 ? 15 : 9;
            line(3,y,x-2,y); line(x+2,y,21,y); p.drawEllipse(QPoint(x,y),2,2);
        }
        break;
    case Search: p.drawEllipse(3,3,13,13); line(14,14,21,21); break;
    case Box:
        p.drawPolygon(QPolygon{{3,7},{12,2},{21,7},{21,17},{12,22},{3,17}});
        line(3,7,12,12); line(12,12,21,7); line(12,12,12,22); line(8,5,16,9); break;
    }
    p.end();
    return QIcon(pix);
}

QString Theme::style()
{
    return QStringLiteral(R"(
        QWidget { font: 10pt "Microsoft YaHei UI"; color:#203d38; }
        QMainWindow, QTabWidget::pane { background:#f3f7f6; border:none; }
        QFrame#mast { background:#103f39; }
        QLabel {background:transparent;}
        QLabel#brand { color:white; font-size:18px; font-weight:bold; }
        QLabel#today { color:#c0ded5; }
        QPushButton#settings { background:#24564e; border:1px solid #46736b; color:white; }
        QPushButton#settings:hover { background:#32685e; }
        QPushButton#settings::menu-indicator { width:0; }
        QTabBar { background:white; }
        QTabBar::tab { background:white; color:#556f69; padding:12px 24px; border-bottom:3px solid white; }
        QTabBar::tab:hover { background:#edf7f3; }
        QTabBar::tab:selected { color:#006858; border-bottom:3px solid #008269; font-weight:bold; }
        QTabWidget#sections::tab-bar { left:16px; }
        QTabWidget#sections { background:white; }
        QTabWidget#reminderLists::pane { border:1px solid #dde7e4; }
        QTabWidget#reminderLists QTabBar::tab { padding:10px 17px; }
        QPushButton, QLineEdit, QComboBox, QAbstractSpinBox, QPlainTextEdit {
            background:white; border:1px solid #cfddd8; border-radius:7px;
            padding:6px 11px; min-height:20px; selection-background-color:#087b65; selection-color:white;
        }
        QComboBox, QAbstractSpinBox { padding-right:20px; }

        QLineEdit:focus, QComboBox:focus, QAbstractSpinBox:focus, QPlainTextEdit:focus { border-color:#008269; }
        QPushButton:hover, QPushButton:focus { background:#eef8f4; border-color:#69ac99; }
        QPushButton:pressed { background:#d6eee6; }
        QPushButton:disabled { color:#869894; background:#f2f5f4; border-color:#dce5e2; }
        QPushButton#addFood, QPushButton#save:enabled, QPushButton#createTag, QPushButton#confirm:enabled, QPushButton#finish {
            background:#00765f; color:white; border-color:#00765f; font-weight:bold;
        }
        QPushButton#addFood:hover, QPushButton#save:hover, QPushButton#createTag:hover, QPushButton#confirm:hover, QPushButton#finish:hover { background:#005f4e; }
        QPushButton#deleteFood:enabled, QPushButton#removeTag:enabled { color:#ac3b37; border-color:#edcdcb; }
        QPushButton#deleteFood:hover, QPushButton#removeTag:hover { background:#fff0ed; }
        QPushButton#clearFilters { border:none; background:transparent; }
        QPushButton#clearFilters:enabled { color:#00765f; }
        QPushButton#clearFilters:hover { background:#e5f2ed; }
        QPushButton[metric="true"] { min-height:78px; max-height:78px; border:1px solid #dce7e2; border-radius:12px; background:white; padding:0; }
        QPushButton[metric="true"]:hover { border-color:#69ac99; background:#fbfffd; }
        QLabel#metricValue { font-size:24px; font-weight:bold; }
        QLabel#muted, QStatusBar { color:#59726c; font-size:12px; }
        QStatusBar { background:#f3f7f6; padding:0 12px 4px; }
        QStatusBar::item { border:none; }
        QTableWidget, QTreeWidget { background:white; alternate-background-color:#f9fbfa; border:1px solid #dae6e1;
            border-radius:9px; selection-background-color:#d8eee6; selection-color:#123e34; outline:none; }
        QTableWidget::item, QTreeWidget::item { padding:3px; border-bottom:1px solid #ecf1ef; }
        QTableWidget::item:selected, QTreeWidget::item:selected { background:#d8eee6; color:#123e34; }
        QHeaderView::section { background:#e8f0ed; color:#44645d; border:none; padding:10px 2px; font-weight:bold; }
        QDialog, QScrollArea, QWidget#fields, QMenu { background:white; border:none; }
        QDialog QLabel#heading { font-size:18px; font-weight:bold; color:#104f42; }
        QDialog QLabel#summary, QDialog QLabel#preview { border-radius:7px; }
        QDialog QCheckBox { spacing:8px; padding:4px; }
        QDialog QCheckBox::indicator:unchecked { width:14px; height:14px; border:1px solid #70988e; border-radius:3px; background:white; }
        QComboBox QAbstractItemView, QCalendarWidget, QCalendarWidget QAbstractItemView {
            background-color:white; alternate-background-color:white; color:#203d38;
            selection-background-color:#00765f; selection-color:white; outline:none;
        }
        QComboBox QAbstractItemView { border:1px solid #aecac1; }
        QCalendarWidget QWidget#qt_calendar_navigationbar,
        QCalendarWidget QToolButton { background-color:white; color:#155c50; }
        QCalendarWidget QToolButton:hover { background-color:#e5f5ee; }
        QMenu { border:1px solid #dce5e2; padding:4px; }
        QMenu::item { padding:8px 24px; }
        QMenu::item:selected, QComboBox QAbstractItemView::item:selected { background:#d8eee6; color:#123e34; }
        QScrollBar:vertical { width:12px; background:#f2f6f4; }
        QScrollBar::handle:vertical { background:#b2cbc2; border-radius:4px; margin:2px; min-height:26px; }
        QScrollBar::add-page:vertical, QScrollBar::sub-page:vertical { background:transparent; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height:0; }
    )");
}
