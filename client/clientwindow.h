#ifndef CLIENTWINDOW_H
#define CLIENTWINDOW_H

#include <QMainWindow>

class QCheckBox;
class QComboBox;
class QGroupBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;
class QSpinBox;
class QTcpSocket;
class QTextBrowser;

// 客户端主窗口：连接设置、在线用户列表、聊天记录与消息发送
class ClientWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ClientWindow(QWidget *parent = nullptr);

private slots:
    void onConnectClicked();
    void onDisconnectClicked();
    void onSendClicked();
    void onDebugToggled(bool on);
    void appendDebugLine(const QString &line);

    void onConnected();
    void onDisconnected();
    void onReadyRead();
    void onSocketError();

private:
    void buildUi();
    void applyStyle();
    void setupLogging();
    void setupNetwork();
    void appendChat(const QString &html);
    void setConnectedUi(bool connected);
    void handleLine(const QString &line);
    void adjustTargetWidth();

    QLineEdit *m_hostEdit;
    QSpinBox *m_portBox;
    QLineEdit *m_nameEdit;
    QPushButton *m_connectButton;
    QPushButton *m_disconnectButton;
    QCheckBox *m_debugCheck;
    QLabel *m_stateLabel;
    QGroupBox *m_userBox;
    QListWidget *m_userList;
    QTextBrowser *m_chatView;
    QComboBox *m_targetBox;
    QLineEdit *m_inputEdit;
    QPushButton *m_sendButton;

    QTcpSocket *m_socket;
    QByteArray m_buffer;
    bool m_manualClose;
};

#endif // CLIENTWINDOW_H
