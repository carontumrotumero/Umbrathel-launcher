#include <QApplication>
#include <QIcon>
#include <QFile>
#include <QFont>
#include "ui/MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("UmbrathelLauncher");
    QApplication::setOrganizationName("Umbrathel");
    QApplication::setWindowIcon(QIcon(":/icons/app-icon.png"));

    QFont font = QApplication::font();
    font.setPointSize(10);
    QApplication::setFont(font);

    QFile themeFile(":/theme/dark.qss");
    if (themeFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        app.setStyleSheet(QString::fromUtf8(themeFile.readAll()));
    }

    MainWindow window;
    window.show();

    return QApplication::exec();
}
