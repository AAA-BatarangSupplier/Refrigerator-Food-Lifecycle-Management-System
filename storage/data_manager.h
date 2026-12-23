#pragma once

#include "refrigerator.h"
#include <QMap>
#include <functional>

struct InventoryState {
    Refrigerator fridge;
    QMap<QString, QString> tags; // tagId -> 名称
    int expiryWarningDays = 3;
};

class DataManager {
public:
    static QString defaultPath();
    explicit DataManager(QString path = defaultPath());
    const InventoryState& state() const { return *state_; }
    QString filePath() const { return path_; }

    // 只在临时副本上修改。写入成功后原批次引用失效，请按 ID 重新查找。
    void update(const std::function<void(InventoryState&)>& change);

private:
    QString path_;
    QByteArray original_;
    std::unique_ptr<InventoryState> state_;
};
