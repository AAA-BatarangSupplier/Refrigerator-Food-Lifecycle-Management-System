#pragma once
#include <QMainWindow>

class DataManager;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(DataManager& manager, QWidget* parent = nullptr);

protected:
    void resizeEvent(QResizeEvent* event) override;

private:
    class InventoryOverview* overview_ = nullptr;
    DataManager& manager_;
    void setupUI();
};

