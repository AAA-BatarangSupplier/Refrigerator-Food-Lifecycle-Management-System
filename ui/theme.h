#include <QColor>
#pragma once
#include <QIcon>
#include <QString>

namespace Theme {
enum Symbol { Fridge, Bell, Clock, Alert, Check, Plus, Edit, Delete, Settings, Search, Box };
QIcon icon(Symbol symbol, QColor color = QColor("#347467"));
void applyLightPalette();
QString style();
}
