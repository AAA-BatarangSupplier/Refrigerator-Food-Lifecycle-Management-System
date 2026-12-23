#pragma once
#include "data_manager.h"

namespace InventoryJson {
QByteArray encode(const InventoryState& state);
std::unique_ptr<InventoryState> decode(const QByteArray& bytes);
}
