#include "clientwindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);

    QFont font(QStringLiteral("Microsoft YaHei"));
    font.setPointSize(10);
    app.setFont(font);
    app.setApplicationName(QStringLiteral("ChatClient"));

    ClientWindow window;
    if (argc > 1) {
        window.setWindowTitle(QStringLiteral("聊天室客户端 - %1").arg(QString::fromLocal8Bit(argv[1])));
    }
    window.show();

    return app.exec();
}
