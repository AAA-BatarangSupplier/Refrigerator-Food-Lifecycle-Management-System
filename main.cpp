#include <QApplication>
#include <theme.h>
#include <QMessageBox>
#include "data_manager.h"
#include "ui/main_window.h"

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setStyle("Fusion");
    Theme::applyLightPalette();
    app.setApplicationName("RefrigeratorManager");
    for (;;) {
        try {
            DataManager manager;
            MainWindow window(manager);
            window.show();
            return app.exec();
        } catch (const std::exception& ex) {
            if (QMessageBox::critical(nullptr, "库存加载失败",
                    QString::fromUtf8(ex.what()) + "\n原文件未修改。修复后可重试。",
                    QMessageBox::Retry | QMessageBox::Close) != QMessageBox::Retry)
                return 1;
        }
    }
}
