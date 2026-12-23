#pragma once

#include "food_item.h"
#include <memory>
#include <vector>

class Refrigerator {
public:
    using Item = std::unique_ptr<FoodItem>;

    static double remainderAfter(double stock, double amount);
    QString add(Item item);
    void edit(const QString& id, Item replacement);
    void remove(const QString& id, std::optional<double> quantity = std::nullopt);

    // 返回已开封批次 ID。只有拆出新批次时才能指定独立检查计划。
    QString openPackage(const QString& id, double quantity, QDate openedDate,
                        int openedDays, QDate today = QDate::currentDate(),
                        std::optional<ReminderPlan> newPlan = std::nullopt);
    void completeCheck(const QString& id, QDate today = QDate::currentDate());

    // 界面只长期保存 ID，修改库存后重新查询。
    const FoodItem& at(const QString& id) const;
    QStringList search(const QString& name = {},
                       std::optional<ManagementType> type = std::nullopt,
                       const QString& tagId = {}) const;
    const QStringList& knownFoodNames() const { return names_; }
    void detachTag(const QString& tagId);
    void restoreKnownNames(const QStringList& names);
    std::size_t size() const { return items_.size(); }

private:
    std::size_t indexOf(const QString& id) const;
    void remember(const QString& name);

    std::vector<Item> items_;
    QStringList names_;
};
