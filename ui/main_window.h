#pragma once
#include <QMainWindow>

class DataManager;

class MainWindow : public QMainWindow
{
    Q_OBJECT
public:
    explicit MainWindow(DataManager& manager, QWidget* parent = nullptr);

private:
    DataManager& manager_;
    void setupUI();
};

