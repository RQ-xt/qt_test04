#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QMainWindow>

class QSpinBox;
class QPushButton;
class QLabel;
class QListWidget;
class QPlainTextEdit;

// 服务器主窗口：服务控制、在线用户列表、服务器日志三部分
class ServerWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ServerWindow(QWidget *parent = nullptr);

private:
    void buildUi();
    void applyStyle();

    QSpinBox *m_portBox;
    QPushButton *m_startButton;
    QPushButton *m_stopButton;
    QLabel *m_stateLabel;
    QListWidget *m_userList;
    QPlainTextEdit *m_logView;
    QLabel *m_summaryLabel;
};

#endif // SERVERWINDOW_H
