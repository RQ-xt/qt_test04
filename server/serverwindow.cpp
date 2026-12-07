#include "serverwindow.h"

#include "functionjob.h"
#include "logger.h"
#include "sessiontask.h"

#include <QCheckBox>
#include <QDateTime>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHostAddress>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QStringList>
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
    // 会话与昵称交给 onSessionClosed 逐个清理，这里只把界面上的在线列表归零，
    // 否则日志里每个会话都会显示“未命名”，剩余连接数也会算错
    m_userList->clear();
    m_userBox->setTitle(QStringLiteral("在线用户 (0)"));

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
    Logger::instance()->log(QStringLiteral("会话 %1 线程就绪，等待 join 报文").arg(task->id()),
                            QStringLiteral("NET"));
    refreshSummary();
}

void ServerWindow::onSessionLine(SessionTask *task, const QString &line)
{
    handleJsonLine(task, line);
}

void ServerWindow::handleJsonLine(SessionTask *task, const QString &line)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        Logger::instance()->log(QStringLiteral("会话 %1 报文格式错误：%2")
                                    .arg(task->id())
                                    .arg(error.errorString()),
                                QStringLiteral("ERROR"));
        QJsonObject err;
        err.insert(QStringLiteral("type"), QStringLiteral("error"));
        err.insert(QStringLiteral("text"), QStringLiteral("报文不是合法的 JSON 对象"));
        sendJson(task, err);
        return;
    }

    const QJsonObject obj = doc.object();
    const QString type = obj.value(QStringLiteral("type")).toString();
    Logger::instance()->log(QStringLiteral("会话 %1 解析 %2：%3").arg(task->id()).arg(type).arg(line),
                            QStringLiteral("JSON"));

    if (type == QStringLiteral("join")) {
        handleJoin(task, obj);
    } else if (type == QStringLiteral("chat")) {
        handleChat(task, obj);
    } else if (type == QStringLiteral("quit")) {
        // 客户端主动退出时立刻释放昵称并广播列表，
        // 否则同名立刻重连会被判为“昵称已被占用”
        releaseSessionName(task);
        QMetaObject::invokeMethod(task, "shutdown", Qt::QueuedConnection);
    } else {
        QJsonObject err;
        err.insert(QStringLiteral("type"), QStringLiteral("error"));
        err.insert(QStringLiteral("text"), QStringLiteral("不支持的消息类型：%1").arg(type));
        sendJson(task, err);
    }
}

void ServerWindow::handleJoin(SessionTask *task, const QJsonObject &obj)
{
    const QString name = obj.value(QStringLiteral("name")).toString().trimmed();
    if (name.isEmpty() || name.size() > 12) {
        QJsonObject err;
        err.insert(QStringLiteral("type"), QStringLiteral("error"));
        err.insert(QStringLiteral("text"), QStringLiteral("昵称不能为空且不超过 12 个字符"));
        sendJson(task, err);
        return;
    }

    if (m_nickNames.contains(task)) {
        QJsonObject err;
        err.insert(QStringLiteral("type"), QStringLiteral("error"));
        err.insert(QStringLiteral("text"), QStringLiteral("你已经加入聊天室"));
        sendJson(task, err);
        return;
    }

    for (const QString &exist : qAsConst(m_nickNames)) {
        if (exist == name) {
            QJsonObject err;
            err.insert(QStringLiteral("type"), QStringLiteral("error"));
            err.insert(QStringLiteral("text"), QStringLiteral("昵称 %1 已被占用").arg(name));
            sendJson(task, err);
            return;
        }
    }

    m_nickNames.insert(task, name);
    task->setName(name);

    QJsonObject welcome;
    welcome.insert(QStringLiteral("type"), QStringLiteral("welcome"));
    welcome.insert(QStringLiteral("id"), task->id());
    welcome.insert(QStringLiteral("name"), name);
    welcome.insert(QStringLiteral("text"),
                   QStringLiteral("欢迎 %1 进入聊天室，当前 %2 人在线").arg(name).arg(m_nickNames.size()));
    sendJson(task, welcome);

    sendUserList();
    sendSystem(QStringLiteral("%1 加入了聊天室").arg(name));
    refreshUserList();

    Logger::instance()->log(QStringLiteral("会话 %1 以昵称 %2 加入，在线 %3 人")
                                .arg(task->id())
                                .arg(name)
                                .arg(m_nickNames.size()),
                            QStringLiteral("JOIN"));
}

void ServerWindow::handleChat(SessionTask *task, const QJsonObject &obj)
{
    if (!m_nickNames.contains(task)) {
        QJsonObject err;
        err.insert(QStringLiteral("type"), QStringLiteral("error"));
        err.insert(QStringLiteral("text"), QStringLiteral("请先加入聊天室再发言"));
        sendJson(task, err);
        return;
    }

    const QString text = obj.value(QStringLiteral("text")).toString().trimmed();
    if (text.isEmpty()) {
        return;
    }

    QString to = obj.value(QStringLiteral("to")).toString();
    if (to.isEmpty()) {
        to = QStringLiteral("all");
    }

    const QString from = m_nickNames.value(task);
    QJsonObject msg;
    msg.insert(QStringLiteral("type"), QStringLiteral("chat"));
    msg.insert(QStringLiteral("from"), from);
    msg.insert(QStringLiteral("text"), text);
    msg.insert(QStringLiteral("to"), to);
    msg.insert(QStringLiteral("time"), QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")));

    if (to == QStringLiteral("all")) {
        broadcastJson(msg);
        Logger::instance()->log(QStringLiteral("广播 %1：%2").arg(from).arg(text),
                                QStringLiteral("SEND"));
        return;
    }

    SessionTask *target = Q_NULLPTR;
    for (auto it = m_nickNames.constBegin(); it != m_nickNames.constEnd(); ++it) {
        if (it.value() == to) {
            target = it.key();
            break;
        }
    }
    if (target == Q_NULLPTR) {
        QJsonObject err;
        err.insert(QStringLiteral("type"), QStringLiteral("error"));
        err.insert(QStringLiteral("text"), QStringLiteral("用户 %1 不在线").arg(to));
        sendJson(task, err);
        return;
    }

    sendJson(target, msg);
    if (target != task) {
        sendJson(task, msg);
    }
    Logger::instance()->log(QStringLiteral("私聊 %1 → %2：%3").arg(from).arg(to).arg(text),
                            QStringLiteral("SEND"));
}

void ServerWindow::sendJson(SessionTask *task, const QJsonObject &obj)
{
    const QString payload = QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
    QMetaObject::invokeMethod(task, "writeLine", Qt::QueuedConnection, Q_ARG(QString, payload));
}

void ServerWindow::broadcastJson(const QJsonObject &obj)
{
    const QString payload = QString::fromUtf8(QJsonDocument(obj).toJson(QJsonDocument::Compact));
    // 广播这些“分发”动作交给线程池，界面线程只做状态更新
    QList<QPointer<SessionTask> > targets;
    for (const QPointer<SessionTask> &task : qAsConst(m_sessions)) {
        if (task) {
            targets.append(task);
        }
    }
    FunctionJob *job = new FunctionJob([targets, payload]() {
        for (const QPointer<SessionTask> &task : targets) {
            if (task) {
                QMetaObject::invokeMethod(task.data(), "writeLine", Qt::QueuedConnection,
                                          Q_ARG(QString, payload));
            }
        }
    });
    m_pool->start(job);
}

void ServerWindow::sendUserList()
{
    QStringList names;
    for (const QString &name : qAsConst(m_nickNames)) {
        names.append(name);
    }
    names.sort();

    QJsonArray array;
    for (const QString &name : qAsConst(names)) {
        array.append(name);
    }
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), QStringLiteral("users"));
    obj.insert(QStringLiteral("list"), array);
    obj.insert(QStringLiteral("count"), array.size());
    broadcastJson(obj);
}

void ServerWindow::sendSystem(const QString &text)
{
    QJsonObject obj;
    obj.insert(QStringLiteral("type"), QStringLiteral("system"));
    obj.insert(QStringLiteral("text"), text);
    obj.insert(QStringLiteral("time"), QDateTime::currentDateTime().toString(QStringLiteral("HH:mm:ss")));
    broadcastJson(obj);
}

void ServerWindow::refreshUserList()
{
    m_userList->clear();
    QStringList names;
    for (const QString &name : qAsConst(m_nickNames)) {
        names.append(name);
    }
    names.sort();
    for (const QString &name : qAsConst(names)) {
        m_userList->addItem(name);
    }
    m_userBox->setTitle(QStringLiteral("在线用户 (%1)").arg(names.size()));
}

void ServerWindow::releaseSessionName(SessionTask *task)
{
    if (!m_nickNames.contains(task)) {
        return;
    }
    const QString name = m_nickNames.take(task);
    Logger::instance()->log(QStringLiteral("会话 %1（%2）主动退出，提前释放昵称")
                                .arg(task->id())
                                .arg(name),
                            QStringLiteral("JOIN"));
    refreshUserList();
    sendUserList();
    sendSystem(QStringLiteral("%1 退出了聊天室").arg(name));
    refreshSummary();
}

void ServerWindow::onSessionClosed(SessionTask *task)
{
    const int id = task->id();
    const QString name = m_nickNames.value(task);

    m_nickNames.remove(task);
    for (int i = 0; i < m_sessions.size(); ++i) {
        if (m_sessions.at(i).data() == task) {
            m_sessions.removeAt(i);
            break;
        }
    }
    task->deleteLater();

    Logger::instance()->log(QStringLiteral("会话 %1（%2）断开，剩余连接 %3")
                                .arg(id)
                                .arg(name.isEmpty() ? QStringLiteral("未命名") : name)
                                .arg(m_sessions.size()),
                            QStringLiteral("NET"));

    if (!name.isEmpty()) {
        sendSystem(QStringLiteral("%1 离开了聊天室").arg(name));
    }
    sendUserList();
    refreshUserList();
    refreshSummary();
}

void ServerWindow::onDebugToggled(bool on)
{
    Logger::instance()->setVerbose(on);
    Logger::instance()->log(on ? QStringLiteral("调试模式已开启，将输出收发报文")
                               : QStringLiteral("调试模式已关闭"),
                            QStringLiteral("DEBUG"));
}
