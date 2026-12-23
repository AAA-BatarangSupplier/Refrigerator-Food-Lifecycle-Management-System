#pragma once
#include <QDate>
#include <optional>
#include <variant>

enum class ShelfLifeUnit { Day, Month, Year };

struct ShelfLife {
    QDate productionDate;
    int value;
    ShelfLifeUnit unit;
};

struct PrintedDate {
    QDate packageDueDate;
    std::optional<QDate> productionDate;
};

// 只保留实际选中的录入方式，便于保存和恢复。
class PackageExpiry {
public:
    using Source = std::variant<ShelfLife, PrintedDate>;
    explicit PackageExpiry(Source source);
    const Source& source() const { return source_; }
    std::optional<QDate> productionDate() const;
    QDate dueDate() const;
    void validateEntry(QDate entry) const;

private:
    Source source_;
};

