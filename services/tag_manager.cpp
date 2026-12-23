#include "tag_manager.h"
#include <stdexcept>

namespace {
QString validatedName(const InventoryState& state, const QString& name, const QString& except = {})
{
    const auto trimmed = name.trimmed();
    if (trimmed.isEmpty()) throw std::invalid_argument("标签名称不能为空");
    for (auto it = state.tags.cbegin(); it != state.tags.cend(); ++it)
        if (it.key() != except && it.value().trimmed().compare(trimmed, Qt::CaseInsensitive) == 0)
            throw std::invalid_argument("已存在同名标签");
    return trimmed;
}
}

QString TagManager::create(InventoryState& state, const QString& name, QString id)
{
    if (id.trimmed().isEmpty() || state.tags.contains(id))
        throw std::invalid_argument("标签编号无效或重复");
    state.tags.insert(id, validatedName(state, name));
    return id;
}

void TagManager::rename(InventoryState& state, const QString& id, const QString& name)
{
    if (!state.tags.contains(id)) throw std::out_of_range("标签已不存在");
    state.tags.insert(id, validatedName(state, name, id));
}

void TagManager::remove(InventoryState& state, const QString& id)
{
    if (!state.tags.contains(id)) throw std::out_of_range("标签已不存在");
    state.fridge.detachTag(id);
    state.tags.remove(id);
}
