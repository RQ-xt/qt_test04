#ifndef SERVERWINDOW_H
#define SERVERWINDOW_H

#include <QList>
#include <QMainWindow>
#include <QPointer>

class QCheckBox;
class QGroupBox;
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
    void broadcastText(const QString &text);
    void refreshSummary();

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
    int m_nextId;
};

#endif // SERVERWINDOW_H
