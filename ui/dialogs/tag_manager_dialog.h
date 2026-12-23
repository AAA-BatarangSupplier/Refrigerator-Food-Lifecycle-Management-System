#pragma once
#include <QDialog>
class DataManager;
class QTreeWidget;
class QLineEdit;
class QLabel;

class TagManagerDialog : public QDialog {
    Q_OBJECT
public:
    explicit TagManagerDialog(DataManager& manager, QWidget* parent = nullptr);

signals:
    void tagsChanged();

private:
    enum class Operation { Create, Rename, Remove };
    void refresh(const QString& selected = {});
    void submit(Operation operation);
    DataManager& manager_;
    QTreeWidget* list_;
    QLineEdit* name_;
    QLabel* message_;
};
