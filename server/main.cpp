#include "serverwindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QFont font(QStringLiteral("Microsoft YaHei"));
    font.setPointSize(10);
    app.setFont(font);
    app.setApplicationName(QStringLiteral("ChatServer"));

    ServerWindow window;
    window.show();

    return app.exec();
}
