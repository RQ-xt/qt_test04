#include "serverwindow.h"

#include "functionjob.h"
#include "logger.h"
#include "sessiontask.h"

#include <QCheckBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHostAddress>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QTcpServer>
#include <QTcpSocket>
#include <QThreadPool>
#include <QTimer>
#include <QVBoxLayout>

ServerWindow::ServerWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_portBox(Q_NULLPTR)
    , m_startButton(Q_NULLPTR)
    , m_stopButton(Q_NULLPTR)
    , m_debugCheck(Q_NULLPTR)
    , m_stateLabel(Q_NULLPTR)
    , m_userBox(Q_NULLPTR)
    , m_userList(Q_NULLPTR)
    , m_logView(Q_NULLPTR)
    , m_summaryLabel(Q_NULLPTR)
    , m_server(new QTcpServer(this))
    , m_pool(new QThreadPool(this))
    , m_nextId(0)
{
    m_pool->setMaxThreadCount(8);

    buildUi();
    applyStyle();
    setupLogging();
    setupNetwork();

    setWindowTitle(QStringLiteral("聊天室服务器 - 多线程版"));
    resize(1020, 700);
}

void ServerWindow::buildUi()
{
    QWidget *central = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(central);
    root->setContentsMargins(14, 12, 14, 10);
    root->setSpacing(10);

    QGroupBox *controlBox = new QGroupBox(QStringLiteral("服务控制"), central);
    QHBoxLayout *controlLayout = new QHBoxLayout(controlBox);
    controlLayout->setContentsMargins(0, 0, 0, 0);
    controlLayout->setSpacing(10);

    QLabel *portCaption = new QLabel(QStringLiteral("监听端口"), controlBox);
    m_portBox = new QSpinBox(controlBox);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(8888);
    m_portBox->setFixedWidth(112);

    m_startButton = new QPushButton(QStringLiteral("启动服务"), controlBox);
    m_stopButton = new QPushButton(QStringLiteral("停止服务"), controlBox);
    m_stopButton->setEnabled(false);

    m_debugCheck = new QCheckBox(QStringLiteral("调试模式"), controlBox);
    m_debugCheck->setChecked(true);

    QLabel *stateCaption = new QLabel(QStringLiteral("运行状态"), controlBox);
    m_stateLabel = new QLabel(QStringLiteral("未启动"), controlBox);
    m_stateLabel->setObjectName(QStringLiteral("stateLabel"));

    controlLayout->addWidget(portCaption);
    controlLayout->addWidget(m_portBox);
    controlLayout->addSpacing(6);
    controlLayout->addWidget(m_startButton);
    controlLayout->addWidget(m_stopButton);
    controlLayout->addStretch(1);
    controlLayout->addWidget(m_debugCheck);
    controlLayout->addSpacing(6);
    controlLayout->addWidget(stateCaption);
    controlLayout->addWidget(m_stateLabel);
    root->addWidget(controlBox);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, central);

    m_userBox = new QGroupBox(QStringLiteral("在线用户 (0)"), splitter);
    QVBoxLayout *userLayout = new QVBoxLayout(m_userBox);
    userLayout->setContentsMargins(0, 0, 0, 0);
    m_userList = new QListWidget(m_userBox);
    userLayout->addWidget(m_userList);
    splitter->addWidget(m_userBox);

    QGroupBox *logBox = new QGroupBox(QStringLiteral("服务器日志"), splitter);
    QVBoxLayout *logLayout = new QVBoxLayout(logBox);
    logLayout->setContentsMargins(0, 0, 0, 0);
    m_logView = new QPlainTextEdit(logBox);
    m_logView->setReadOnly(true);
    m_logView->setMaximumBlockCount(2000);
    logLayout->addWidget(m_logView);
    splitter->addWidget(logBox);

    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes(QList<int>() << 220 << 740);
    root->addWidget(splitter, 1);

    setCentralWidget(central);

    m_summaryLabel = new QLabel(QStringLiteral("客户端连接数 0    线程池 8 线程"), this);
    statusBar()->setSizeGripEnabled(false);
    statusBar()->setContentsMargins(10, 4, 10, 4);
    statusBar()->addPermanentWidget(m_summaryLabel);
    statusBar()->showMessage(QStringLiteral("就绪"));
}

void ServerWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(
        "QMainWindow { background: #f4f6fa; }"
        "QGroupBox { background: #ffffff; border: 1px solid #d8dee9; border-radius: 6px;"
        "  margin-top: 28px; padding: 14px 10px 10px 10px; font-weight: bold; font-size: 10pt;"
        "  color: #33415c; }"
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left;"
        "  left: 10px; padding: 0 6px; }"
        "QPushButton { background: #ffffff; border: 1px solid #c3cbd8; border-radius: 4px;"
        "  padding: 5px 16px; color: #2b3648; }"
        "QPushButton:hover { background: #eaf1ff; border-color: #2d6cdf; }"
        "QPushButton:disabled { color: #9aa4b2; background: #f2f4f7; border-color: #dde3ec; }"
        "#primaryButton { background: #2d6cdf; border-color: #2d6cdf; color: #ffffff; }"
        "#primaryButton:hover { background: #3a7bec; }"
        "#stateLabel { color: #b0451c; font-weight: bold; }"
        "QCheckBox { color: #33415c; font-weight: normal; }"
        "QPlainTextEdit { border: 1px solid #d8dee9; border-radius: 4px;"
        "  background: #fbfcfe; font-family: Consolas; font-size: 9pt; }"
        "QListWidget { border: 1px solid #d8dee9; border-radius: 4px; background: #fbfcfe; }"
        "QSpinBox { border: 1px solid #c3cbd8; border-radius: 4px; padding: 2px 2px; background: #ffffff; }"
        "QSpinBox:disabled { color: #8a94a3; background: #f2f4f7; border-color: #dde3ec; }"
        ));
    m_startButton->setObjectName(QStringLiteral("primaryButton"));
}

void ServerWindow::setupLogging()
{
    Logger *logger = Logger::instance();
    logger->init(QStringLiteral("server"));
    logger->setEchoEnabled(true);
    logger->setVerbose(m_debugCheck->isChecked());

    connect(logger, &Logger::lineAdded, this, &ServerWindow::appendLog);
    connect(m_startButton, &QPushButton::clicked, this, &ServerWindow::onStartClicked);
    connect(m_stopButton, &QPushButton::clicked, this, &ServerWindow::onStopClicked);
    connect(m_debugCheck, &QCheckBox::toggled, this, &ServerWindow::onDebugToggled);

    logger->log(QStringLiteral("服务端界面初始化完成，槽函数原型已注册"));
    logger->log(QStringLiteral("日志文件：%1").arg(logger->logFilePath()));
}

void ServerWindow::setupNetwork()
{
    connect(m_server, &QTcpServer::newConnection, this, &ServerWindow::onNewConnection);

    QTimer *timer = new QTimer(this);
    connect(timer, &QTimer::timeout, this, &ServerWindow::refreshSummary);
    timer->start(800);
}

void ServerWindow::appendLog(const QString &line)
{
    m_logView->appendPlainText(line);
}

void ServerWindow::refreshSummary()
{
    m_summaryLabel->setText(QStringLiteral("客户端连接数 %1    线程池 %2 线程")
                                .arg(m_sessions.size())
                                .arg(m_pool->maxThreadCount()));
}

void ServerWindow::onStartClicked()
{
    if (m_server->isListening()) {
        return;
    }
    startServer();
}

void ServerWindow::startServer()
{
    const quint16 port = static_cast<quint16>(m_portBox->value());
    if (!m_server->listen(QHostAddress::Any, port)) {
        Logger::instance()->log(QStringLiteral("监听端口 %1 失败：%2")
                                    .arg(port)
                                    .arg(m_server->errorString()),
                                QStringLiteral("ERROR"));
        statusBar()->showMessage(QStringLiteral("启动失败：端口可能被占用"));
        return;
    }

    m_stateLabel->setText(QStringLiteral("运行中 · 端口 %1").arg(port));
    m_startButton->setEnabled(false);
    m_stopButton->setEnabled(true);
    m_portBox->setEnabled(false);
    QLineEdit *portEdit = m_portBox->findChild<QLineEdit *>();
    if (portEdit != Q_NULLPTR) {
        portEdit->deselect();
    }
    statusBar()->showMessage(QStringLiteral("服务已启动，等待客户端连接"));

    Logger::instance()->log(QStringLiteral("服务器已启动，监听 0.0.0.0:%1，线程池上限 %2")
                                .arg(port)
                                .arg(m_pool->maxThreadCount()),
                            QStringLiteral("SERVER"));
    refreshSummary();
}

void ServerWindow::onStopClicked()
{
    stopServer();
}

void ServerWindow::stopServer()
{
    if (m_server->isListening()) {
        m_server->close();
        Logger::instance()->log(QStringLiteral("服务器已停止监听"), QStringLiteral("SERVER"));
    }

    const QList<QPointer<SessionTask> > sessions = m_sessions;
    for (const QPointer<SessionTask> &task : sessions) {
        if (task) {
            QMetaObject::invokeMethod(task.data(), "shutdown", Qt::QueuedConnection);
        }
    }
    m_sessions.clear();
    m_userList->clear();

    m_stateLabel->setText(QStringLiteral("未启动"));
    m_startButton->setEnabled(true);
    m_stopButton->setEnabled(false);
    m_portBox->setEnabled(true);
    statusBar()->showMessage(QStringLiteral("服务已停止"));
    refreshSummary();
}

void ServerWindow::onNewConnection()
{
    while (m_server->hasPendingConnections()) {
        QTcpSocket *socket = m_server->nextPendingConnection();
        if (socket == Q_NULLPTR) {
            break;
        }
        ++m_nextId;
        SessionTask *task = new SessionTask(socket, m_nextId);
        connect(task, &SessionTask::sessionReady, this, &ServerWindow::onSessionReady);
        connect(task, &SessionTask::lineReceived, this, &ServerWindow::onSessionLine);
        connect(task, &SessionTask::sessionClosed, this, &ServerWindow::onSessionClosed);

        m_sessions.append(task);
        task->start();

        Logger::instance()->log(QStringLiteral("接受新连接，分派给会话 %1").arg(m_nextId),
                                QStringLiteral("NET"));
    }
    refreshSummary();
}

void ServerWindow::onSessionReady(SessionTask *task)
{
    const QString welcome = QStringLiteral("欢迎使用多用户聊天室，你是第 %1 位连接的用户，发送内容即可广播给所有人")
                                .arg(m_sessions.size());
    QMetaObject::invokeMethod(task, "writeLine", Qt::QueuedConnection, Q_ARG(QString, welcome));

    m_userList->addItem(QStringLiteral("用户%1").arg(task->id()));
    m_userBox->setTitle(QStringLiteral("在线用户 (%1)").arg(m_sessions.size()));

    broadcastText(QStringLiteral("[系统] 用户%1 加入了聊天室").arg(task->id()));
    refreshSummary();
}

void ServerWindow::onSessionLine(SessionTask *task, const QString &line)
{
    Logger::instance()->log(QStringLiteral("会话 %1 收到：%2").arg(task->id()).arg(line),
                            QStringLiteral("RECV"));
    broadcastText(QStringLiteral("[用户%1] %2").arg(task->id()).arg(line));
}

void ServerWindow::onSessionClosed(SessionTask *task)
{
    const int id = task->id();
    for (int i = 0; i < m_sessions.size(); ++i) {
        if (m_sessions.at(i).data() == task) {
            m_sessions.removeAt(i);
            break;
        }
    }
    task->deleteLater();

    for (int i = 0; i < m_userList->count(); ++i) {
        if (m_userList->item(i)->text().startsWith(QStringLiteral("用户%1 ").arg(id))) {
            delete m_userList->takeItem(i);
            break;
        }
    }
    m_userBox->setTitle(QStringLiteral("在线用户 (%1)").arg(m_sessions.size()));

    Logger::instance()->log(QStringLiteral("会话 %1 断开，剩余连接 %2").arg(id).arg(m_sessions.size()),
                            QStringLiteral("NET"));
    broadcastText(QStringLiteral("[系统] 用户%1 离开了聊天室").arg(id));
    refreshSummary();
}

void ServerWindow::broadcastText(const QString &text)
{
    // 广播的遍历与投递交给线程池，界面线程不做长循环
    QList<QPointer<SessionTask> > targets = m_sessions;
    FunctionJob *job = new FunctionJob([targets, text]() {
        for (const QPointer<SessionTask> &task : targets) {
            if (task) {
                QMetaObject::invokeMethod(task.data(), "writeLine", Qt::QueuedConnection,
                                          Q_ARG(QString, text));
            }
        }
    });
    m_pool->start(job);
}

void ServerWindow::onDebugToggled(bool on)
{
    Logger::instance()->setVerbose(on);
    Logger::instance()->log(on ? QStringLiteral("调试模式已开启，将输出收发报文")
                               : QStringLiteral("调试模式已关闭"),
                            QStringLiteral("DEBUG"));
}
