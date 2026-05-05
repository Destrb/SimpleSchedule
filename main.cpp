#include "LoginSystemQt.h"
#include <QtWidgets/QApplication>
#include<qlabel.h>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    LoginSystemQt window;


    window.setWindowTitle("LoginQt");
    window.show();
    return app.exec();
}
