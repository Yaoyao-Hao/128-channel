#include "mainwindow.h"
#include <QLoggingCategory>
#include <QApplication>
#include "homegui.h"

int main(int argc, char *argv[])
{


    QApplication a(argc, argv);
    qputenv("QT_BLUETOOTH_BACKEND", "win32");  // 强制使用 Win32 后端

    QLoggingCategory::setFilterRules(QStringLiteral("qt.bluetooth* = true"));

    HomeGui h;
    h.show();
   // MainWindow w;
   // w.show();
    return a.exec();
}
