#include "mainwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    /*======================登录校验==========================*/
    // LoginWindow login;
    // login.show();
    // MainWindow w;
    // QObject::connect(&login, &LoginWindow::loginSuccess, [&](){
    //     w.show();
    // });
    return QCoreApplication::exec();
}
