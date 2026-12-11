#include "CafeWindow.h"

#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);

    CafeWindow window;
    window.show();

    return app.exec();
}
