#include <QApplication>
#include <QIcon>
#include "ui/MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    QApplication::setApplicationName("UmbrathelLauncher");
    QApplication::setOrganizationName("Umbrathel");
    QApplication::setWindowIcon(QIcon(":/icons/app-icon.png"));

    MainWindow window;
    window.show();

    return QApplication::exec();
}
