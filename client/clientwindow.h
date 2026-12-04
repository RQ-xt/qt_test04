#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QMainWindow>

class QLabel;
class QLineEdit;
class QPushButton;
class QListWidget;
class QTextBrowser;
class QComboBox;
class QSpinBox;

// 客户端主窗口：连接设置、在线用户列表、聊天记录与消息发送
class ClientWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ClientWindow(QWidget *parent = nullptr);

private:
    void buildUi();
    void applyStyle();

    QLineEdit *m_hostEdit;
    QSpinBox *m_portBox;
    QLineEdit *m_nameEdit;
    QPushButton *m_connectButton;
    QPushButton *m_disconnectButton;
    QLabel *m_stateLabel;
    QListWidget *m_userList;
    QTextBrowser *m_chatView;
    QComboBox *m_targetBox;
    QLineEdit *m_inputEdit;
    QPushButton *m_sendButton;
};

#endif // CLIENTWINDOW_H
