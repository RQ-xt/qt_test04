#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QHash>
#include <QList>
#include <QMainWindow>
#include <QPointer>

class QCheckBox;
class QGroupBox;
class QJsonObject;
class QLabel;
class QListWidget;
class QPlainTextEdit;
class QPushButton;
class QSpinBox;
class QTcpServer;
class QThreadPool;
class SessionTask;

// 服务器主窗口：服务控制、在线用户列表、服务器日志三部分
class ServerWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit ServerWindow(QWidget *parent = nullptr);

private slots:
    void onStartClicked();
    void onStopClicked();
    void onDebugToggled(bool on);
    void appendLog(const QString &line);

    void onNewConnection();
    void onSessionReady(SessionTask *task);
    void onSessionLine(SessionTask *task, const QString &line);
    void onSessionClosed(SessionTask *task);

private:
    void buildUi();
    void applyStyle();
    void setupLogging();
    void setupNetwork();
    void startServer();
    void stopServer();
    void refreshSummary();

    // 协议处理
    void handleJsonLine(SessionTask *task, const QString &line);
    void handleJoin(SessionTask *task, const QJsonObject &obj);
    void handleChat(SessionTask *task, const QJsonObject &obj);
    void sendJson(SessionTask *task, const QJsonObject &obj);
    void broadcastJson(const QJsonObject &obj);
    void sendUserList();
    void sendSystem(const QString &text);
    void refreshUserList();
    void releaseSessionName(SessionTask *task);

    QSpinBox *m_portBox;
    QPushButton *m_startButton;
    QPushButton *m_stopButton;
    QCheckBox *m_debugCheck;
    QLabel *m_stateLabel;
    QGroupBox *m_userBox;
    QListWidget *m_userList;
    QPlainTextEdit *m_logView;
    QLabel *m_summaryLabel;

    QTcpServer *m_server;
    QThreadPool *m_pool;
    QList<QPointer<SessionTask> > m_sessions;
    QHash<SessionTask *, QString> m_nickNames;
    int m_nextId;
};

#endif // SERVERWINDOW_H
