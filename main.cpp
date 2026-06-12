#include "mainwindow.h"
#include "ui/theme.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    UiTheme::apply(a);
    MainWindow w;
    w.show();
    return QCoreApplication::exec();
}
