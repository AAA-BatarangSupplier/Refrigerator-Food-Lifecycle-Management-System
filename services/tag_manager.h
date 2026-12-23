#pragma once
#include "data_manager.h"

class TagManager {
public:
    static QString create(InventoryState& state, const QString& name,
                          QString id = QUuid::createUuid().toString(QUuid::WithoutBraces));
    static void rename(InventoryState& state, const QString& id, const QString& name);
    static void remove(InventoryState& state, const QString& id);
};
