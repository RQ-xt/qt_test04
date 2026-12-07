#include "clientwindow.h"

#include "logger.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QStringList>
#include <QTcpSocket>
#include <QTextBrowser>
#include <QVBoxLayout>

ClientWindow::ClientWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_hostEdit(Q_NULLPTR)
    , m_portBox(Q_NULLPTR)
    , m_nameEdit(Q_NULLPTR)
    , m_connectButton(Q_NULLPTR)
    , m_disconnectButton(Q_NULLPTR)
    , m_debugCheck(Q_NULLPTR)
    , m_stateLabel(Q_NULLPTR)
    , m_userBox(Q_NULLPTR)
    , m_userList(Q_NULLPTR)
    , m_chatView(Q_NULLPTR)
    , m_targetBox(Q_NULLPTR)
    , m_inputEdit(Q_NULLPTR)
    , m_sendButton(Q_NULLPTR)
    , m_socket(Q_NULLPTR)
    , m_manualClose(false)
    , m_rejectedJoin(false)
{
    buildUi();
    applyStyle();
    setupLogging();
    setupNetwork();
    setWindowTitle(QStringLiteral("聊天室客户端"));
    resize(980, 700);
}

void ClientWindow::buildUi()
{
    QWidget *central = new QWidget(this);
    QVBoxLayout *root = new QVBoxLayout(central);
    root->setContentsMargins(14, 12, 14, 10);
    root->setSpacing(10);

    QGroupBox *connBox = new QGroupBox(QStringLiteral("连接设置"), central);
    QHBoxLayout *connLayout = new QHBoxLayout(connBox);
    connLayout->setContentsMargins(0, 0, 0, 0);
    connLayout->setSpacing(8);

    connLayout->addWidget(new QLabel(QStringLiteral("服务器"), connBox));
    m_hostEdit = new QLineEdit(QStringLiteral("127.0.0.1"), connBox);
    m_hostEdit->setFixedWidth(140);
    connLayout->addWidget(m_hostEdit);

    connLayout->addWidget(new QLabel(QStringLiteral("端口"), connBox));
    m_portBox = new QSpinBox(connBox);
    m_portBox->setRange(1024, 65535);
    m_portBox->setValue(8888);
    m_portBox->setFixedWidth(104);
    connLayout->addWidget(m_portBox);

    connLayout->addWidget(new QLabel(QStringLiteral("昵称"), connBox));
    m_nameEdit = new QLineEdit(QStringLiteral("张三"), connBox);
    m_nameEdit->setFixedWidth(110);
    m_nameEdit->setToolTip(QStringLiteral("昵称最多 12 个字符"));
    connLayout->addWidget(m_nameEdit);

    m_connectButton = new QPushButton(QStringLiteral("连接"), connBox);
    m_disconnectButton = new QPushButton(QStringLiteral("断开"), connBox);
    m_disconnectButton->setEnabled(false);
    connLayout->addWidget(m_connectButton);
    connLayout->addWidget(m_disconnectButton);

    m_debugCheck = new QCheckBox(QStringLiteral("调试"), connBox);
    m_debugCheck->setChecked(true);
    connLayout->addWidget(m_debugCheck);

    connLayout->addStretch(1);
    connLayout->addWidget(new QLabel(QStringLiteral("状态"), connBox));
    m_stateLabel = new QLabel(QStringLiteral("未连接"), connBox);
    m_stateLabel->setObjectName(QStringLiteral("stateLabel"));
    connLayout->addWidget(m_stateLabel);

    root->addWidget(connBox);

    QSplitter *splitter = new QSplitter(Qt::Horizontal, central);

    m_userBox = new QGroupBox(QStringLiteral("在线用户 (0)"), splitter);
    QVBoxLayout *userLayout = new QVBoxLayout(m_userBox);
    userLayout->setContentsMargins(0, 0, 0, 0);
    m_userList = new QListWidget(m_userBox);
    userLayout->addWidget(m_userList);
    splitter->addWidget(m_userBox);

    QWidget *rightPane = new QWidget(splitter);
    QVBoxLayout *rightLayout = new QVBoxLayout(rightPane);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(8);

    QGroupBox *chatBox = new QGroupBox(QStringLiteral("聊天记录"), rightPane);
    QVBoxLayout *chatLayout = new QVBoxLayout(chatBox);
    chatLayout->setContentsMargins(0, 0, 0, 0);
    chatLayout->setSpacing(8);
    m_chatView = new QTextBrowser(chatBox);
    chatLayout->addWidget(m_chatView, 1);
    rightLayout->addWidget(chatBox, 1);

    // 发送行独立放在分组框外面，避免被分组框边框切掉下半截字
    QWidget *sendBar = new QWidget(rightPane);
    QHBoxLayout *sendLayout = new QHBoxLayout(sendBar);
    sendLayout->setContentsMargins(0, 0, 0, 0);
    sendLayout->setSpacing(8);
    QLabel *targetLabel = new QLabel(QStringLiteral("发送给"), sendBar);
    targetLabel->setMinimumHeight(40);
    targetLabel->setAlignment(Qt::AlignVCenter | Qt::AlignLeft);
    sendLayout->addWidget(targetLabel);
    m_targetBox = new QComboBox(sendBar);
    m_targetBox->addItem(QStringLiteral("所有人"));
    m_targetBox->setFixedWidth(200);
    m_targetBox->setFixedHeight(40);
    sendLayout->addWidget(m_targetBox);
    m_inputEdit = new QLineEdit(sendBar);
    m_inputEdit->setPlaceholderText(QStringLiteral("输入消息，回车或点击发送"));
    m_inputEdit->setFixedHeight(40);
    sendLayout->addWidget(m_inputEdit, 1);
    m_sendButton = new QPushButton(QStringLiteral("发送"), sendBar);
    m_sendButton->setFixedHeight(40);
    m_sendButton->setEnabled(false);
    sendLayout->addWidget(m_sendButton);
    rightLayout->addWidget(sendBar);
    splitter->addWidget(rightPane);

    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    splitter->setSizes(QList<int>() << 210 << 710);
    root->addWidget(splitter, 1);

    setCentralWidget(central);
    statusBar()->setSizeGripEnabled(false);
    statusBar()->setContentsMargins(10, 4, 10, 4);
    statusBar()->showMessage(QStringLiteral("未连接服务器"));
}

void ClientWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(
        "QMainWindow { background: #f4f6fa; }"
        "QGroupBox { background: #ffffff; border: 1px solid #d8dee9; border-radius: 6px;"
        "  margin-top: 28px; padding: 14px 10px 10px 10px; font-weight: bold; font-size: 10pt;"
        "  color: #33415c; }"
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left;"
        "  left: 10px; padding: 0 6px; }"
        // 分组框的粗体 10pt 会被子控件继承，把子控件字号字体复位，
        // 否则中文在这个高度的组合框里上下会被裁掉
        "QGroupBox QLabel, QGroupBox QComboBox, QGroupBox QLineEdit, QGroupBox QPushButton,"
        "  QGroupBox QListWidget, QGroupBox QTextBrowser, QGroupBox QCheckBox {"
        "  font-weight: normal; font-size: 9pt; }"
        "QPushButton { background: #ffffff; border: 1px solid #c3cbd8; border-radius: 4px;"
        "  padding: 5px 16px; color: #2b3648; }"
        "QPushButton:hover { background: #eaf1ff; border-color: #2d6cdf; }"
        "QPushButton:disabled { color: #9aa4b2; background: #f2f4f7; border-color: #dde3ec; }"
        "#primaryButton { background: #2d6cdf; border-color: #2d6cdf; color: #ffffff; }"
        "#primaryButton:hover { background: #3a7bec; }"
        "#stateLabel { color: #b0451c; font-weight: bold; }"
        "QCheckBox { color: #33415c; font-weight: normal; }"
        "QTextBrowser { border: 1px solid #d8dee9; border-radius: 4px; background: #fbfcfe; }"
        "QListWidget { border: 1px solid #d8dee9; border-radius: 4px; background: #fbfcfe; }"
        "QLineEdit, QSpinBox { border: 1px solid #c3cbd8; border-radius: 4px;"
        "  padding: 3px 4px; background: #ffffff; }"
        "QComboBox QAbstractItemView { background: #ffffff; border: 1px solid #c3cbd8;"
        "  selection-background-color: #eaf1ff; selection-color: #2b3648; }"
        "QSpinBox:disabled, QLineEdit:disabled { color: #8a94a3; background: #f2f4f7;"
        "  border-color: #dde3ec; }"
        ));
    m_connectButton->setObjectName(QStringLiteral("primaryButton"));
}

void ClientWindow::setupLogging()
{
    Logger *logger = Logger::instance();
    logger->init(QStringLiteral("client"));
    logger->setEchoEnabled(true);
    logger->setVerbose(m_debugCheck->isChecked());

    connect(logger, &Logger::lineAdded, this, &ClientWindow::appendDebugLine);
    connect(m_connectButton, &QPushButton::clicked, this, &ClientWindow::onConnectClicked);
    connect(m_disconnectButton, &QPushButton::clicked, this, &ClientWindow::onDisconnectClicked);
    connect(m_sendButton, &QPushButton::clicked, this, &ClientWindow::onSendClicked);
    connect(m_inputEdit, &QLineEdit::returnPressed, this, &ClientWindow::onSendClicked);
    connect(m_debugCheck, &QCheckBox::toggled, this, &ClientWindow::onDebugToggled);

    logger->log(QStringLiteral("客户端界面初始化完成，槽函数原型已注册"));
    logger->log(QStringLiteral("日志文件：%1").arg(logger->logFilePath()));
}

void ClientWindow::setupNetwork()
{
    m_socket = new QTcpSocket(this);
    connect(m_socket, &QTcpSocket::connected, this, &ClientWindow::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ClientWindow::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ClientWindow::onReadyRead);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QTcpSocket::error),
            this, [this](QAbstractSocket::SocketError) { onSocketError(); });
}

void ClientWindow::appendChat(const QString &html)
{
    m_chatView->append(html);
}

void ClientWindow::appendDebugLine(const QString &line)
{
    if (!m_debugCheck->isChecked()) {
        return;
    }
    // 聊天正文已单独展示，这里只保留连接、线程等诊断信息
    if (line.contains(QStringLiteral("[RECV]")) || line.contains(QStringLiteral("[SEND]"))) {
        return;
    }
    appendChat(QStringLiteral("<span style=\"color:#8b95a5;font-size:9pt;\">%1</span>")
                   .arg(line.toHtmlEscaped()));
}

void ClientWindow::setConnectedUi(bool connected)
{
    m_connectButton->setEnabled(!connected);
    m_disconnectButton->setEnabled(connected);
    m_sendButton->setEnabled(connected);
    m_hostEdit->setEnabled(!connected);
    m_portBox->setEnabled(!connected);
    m_nameEdit->setEnabled(!connected);
}

void ClientWindow::onConnectClicked()
{
    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        // 上一次断开还没收尾（ClosingState/ConnectingState）时点击连接，
        // 旧代码直接 return，界面毫无反应，看起来“连上了但没显示、发不出消息”。
        // 这里强制中止旧连接再重新建立，保证点击必定生效。
        Logger::instance()->log(QStringLiteral("检测到旧连接尚未关闭，强制中止后重连"), QStringLiteral("NET"));
        m_socket->abort();
        m_buffer.clear();
    }
    const QString nick = m_nameEdit->text().trimmed();
    if (nick.isEmpty()) {
        statusBar()->showMessage(QStringLiteral("请先填写昵称"));
        return;
    }
    // 服务端只接受 12 个字符以内的昵称。以前这里是连上之后才被服务端拒掉，
    // 此时昵称框已被 setConnectedUi(true) 禁用，只能先点“断开”才能改名，
    // 现在连接前就拦下来，输入框保持可编辑并整段选中，直接重输即可。
    if (nick.size() > 12) {
        statusBar()->showMessage(QStringLiteral("昵称不能超过 12 个字符（当前 %1 个）").arg(nick.size()));
        m_nameEdit->setFocus();
        m_nameEdit->selectAll();
        Logger::instance()->log(QStringLiteral("昵称长度 %1 超过上限 12，已阻止连接").arg(nick.size()),
                                QStringLiteral("NET"));
        return;
    }

    m_buffer.clear();
    m_stateLabel->setText(QStringLiteral("连接中…"));
    statusBar()->showMessage(QStringLiteral("正在连接 %1:%2").arg(m_hostEdit->text()).arg(m_portBox->value()));
    Logger::instance()->log(QStringLiteral("发起连接 %1:%2，昵称 %3")
                                .arg(m_hostEdit->text())
                                .arg(m_portBox->value())
                                .arg(nick),
                            QStringLiteral("NET"));

    m_connectButton->setEnabled(false);
    m_socket->connectToHost(m_hostEdit->text(), static_cast<quint16>(m_portBox->value()));
}

void ClientWindow::onConnected()
{
    setConnectedUi(true);
    m_buffer.clear();
    appendChat(QStringLiteral("<span style=\"color:#2f7d32;\">[系统] 已连接到服务器，正在申请加入聊天室</span>"));

    QJsonObject join;
    join.insert(QStringLiteral("type"), QStringLiteral("join"));
    join.insert(QStringLiteral("name"), m_nameEdit->text().trimmed());
    m_socket->write(QJsonDocument(join).toJson(QJsonDocument::Compact));
    m_socket->write("\n");

    Logger::instance()->log(QStringLiteral("socket 已连接，本地端口 %1，已发送 join")
                                .arg(m_socket->localPort()),
                            QStringLiteral("NET"));
}

void ClientWindow::onDisconnected()
{
    m_stateLabel->setText(QStringLiteral("未连接"));
    setConnectedUi(false);
    m_buffer.clear();
    m_userList->clear();
    m_userBox->setTitle(QStringLiteral("在线用户 (0)"));
    m_targetBox->clear();
    m_targetBox->addItem(QStringLiteral("所有人"));
    statusBar()->showMessage(QStringLiteral("与服务器断开连接"));
    Logger::instance()->log(QStringLiteral("socket 已断开"), QStringLiteral("NET"));
    if (m_rejectedJoin) {
        // 昵称被服务端拒绝（超长或被占用）时，回到“可改名”的状态，
        // 不用再点一次“断开”才能重新输入
        appendChat(QStringLiteral("<span style=\"color:#b0451c;\">[系统] 昵称未通过校验，请修改昵称后重新连接</span>"));
        statusBar()->showMessage(QStringLiteral("昵称未通过校验，请修改昵称后重新连接"));
        m_nameEdit->setFocus();
        m_nameEdit->selectAll();
        m_rejectedJoin = false;
    } else if (m_manualClose) {
        appendChat(QStringLiteral("<span style=\"color:#b0451c;\">[系统] 已退出聊天室</span>"));
    } else {
        appendChat(QStringLiteral("<span style=\"color:#b0451c;\">[系统] 连接被服务器关闭或网络中断</span>"));
        statusBar()->showMessage(QStringLiteral("连接已断开，可重新连接"));
    }
    m_manualClose = false;
}

void ClientWindow::onReadyRead()
{
    m_buffer += m_socket->readAll();
    while (true) {
        const int idx = m_buffer.indexOf('\n');
        if (idx < 0) {
            break;
        }
        const QString line = QString::fromUtf8(m_buffer.left(idx)).trimmed();
        m_buffer.remove(0, idx + 1);
        if (!line.isEmpty()) {
            handleLine(line);
        }
    }
    if (m_buffer.size() > 64 * 1024) {
        m_buffer.clear();
    }
}

void ClientWindow::handleLine(const QString &line)
{
    QJsonParseError error;
    const QJsonDocument doc = QJsonDocument::fromJson(line.toUtf8(), &error);
    if (error.error != QJsonParseError::NoError || !doc.isObject()) {
        appendChat(line.toHtmlEscaped());
        return;
    }

    const QJsonObject obj = doc.object();
    const QString type = obj.value(QStringLiteral("type")).toString();
    const QString time = obj.value(QStringLiteral("time")).toString();
    const QString me = m_nameEdit->text().trimmed();

    if (type == QStringLiteral("welcome")) {
        m_stateLabel->setText(QStringLiteral("已连接 · %1").arg(obj.value(QStringLiteral("name")).toString()));
        appendChat(QStringLiteral("<span style=\"color:#2f7d32;\">[系统] %1</span>")
                       .arg(obj.value(QStringLiteral("text")).toString().toHtmlEscaped()));
        statusBar()->showMessage(QStringLiteral("已加入聊天室"));
    } else if (type == QStringLiteral("users")) {
        const QJsonArray list = obj.value(QStringLiteral("list")).toArray();
        m_userList->clear();
        m_targetBox->clear();
        m_targetBox->addItem(QStringLiteral("所有人"));
        for (const QJsonValue &value : list) {
            const QString name = value.toString();
            m_userList->addItem(name == me ? QStringLiteral("%1（我）").arg(name) : name);
            if (name != me) {
                m_targetBox->addItem(name);
            }
        }
        m_userBox->setTitle(QStringLiteral("在线用户 (%1)").arg(list.size()));
    } else if (type == QStringLiteral("chat")) {
        const QString from = obj.value(QStringLiteral("from")).toString();
        const QString text = obj.value(QStringLiteral("text")).toString();
        const QString to = obj.value(QStringLiteral("to")).toString();
        if (to == QStringLiteral("all")) {
            appendChat(QStringLiteral("<span style=\"color:#6b7686;\">[%1]</span> <b>%2</b>：%3")
                           .arg(time, from.toHtmlEscaped(), text.toHtmlEscaped()));
        } else {
            appendChat(QStringLiteral("<span style=\"color:#8a5cd0;\">[%1 私聊]</span> <b>%2</b> → %3：%4")
                           .arg(time, from.toHtmlEscaped(), to.toHtmlEscaped(), text.toHtmlEscaped()));
        }
    } else if (type == QStringLiteral("system")) {
        appendChat(QStringLiteral("<span style=\"color:#8b95a5;\">[%1] %2</span>")
                       .arg(time, obj.value(QStringLiteral("text")).toString().toHtmlEscaped()));
    } else if (type == QStringLiteral("error")) {
        const QString text = obj.value(QStringLiteral("text")).toString();
        appendChat(QStringLiteral("<span style=\"color:#b0451c;\">[错误] %1</span>").arg(text.toHtmlEscaped()));
        statusBar()->showMessage(text);
        if (text.contains(QStringLiteral("昵称"))) {
            // 服务端以“昵称”打头的错误都意味着这次 join 失败：连接留着没用，
            // 断开后昵称框才会重新启用，用户可以直接改名重连。
            m_stateLabel->setText(QStringLiteral("昵称无效，已断开"));
            m_userList->clear();
            m_userBox->setTitle(QStringLiteral("在线用户 (0)"));
            m_targetBox->clear();
            m_targetBox->addItem(QStringLiteral("所有人"));
            m_sendButton->setEnabled(false);
            m_rejectedJoin = true;
            m_socket->disconnectFromHost();
        }
    }
}

void ClientWindow::onSendClicked()
{
    const QString text = m_inputEdit->text().trimmed();
    if (text.isEmpty()) {
        return;
    }
    if (m_socket->state() != QAbstractSocket::ConnectedState) {
        statusBar()->showMessage(QStringLiteral("尚未连接服务器，无法发送"));
        return;
    }

    const QString target = m_targetBox->currentText();
    QJsonObject msg;
    msg.insert(QStringLiteral("type"), QStringLiteral("chat"));
    msg.insert(QStringLiteral("text"), text);
    msg.insert(QStringLiteral("to"), target == QStringLiteral("所有人") ? QStringLiteral("all") : target);
    m_socket->write(QJsonDocument(msg).toJson(QJsonDocument::Compact));
    m_socket->write("\n");
    m_inputEdit->clear();
    Logger::instance()->log(QStringLiteral("发送消息给 %1：%2").arg(target).arg(text),
                            QStringLiteral("SEND"));
}

void ClientWindow::onDisconnectClicked()
{
    m_manualClose = true;
    Logger::instance()->log(QStringLiteral("用户主动断开连接，先发送 quit 报文"), QStringLiteral("NET"));
    QJsonObject quit;
    quit.insert(QStringLiteral("type"), QStringLiteral("quit"));
    if (m_socket->state() == QAbstractSocket::ConnectedState) {
        m_socket->write(QJsonDocument(quit).toJson(QJsonDocument::Compact));
        m_socket->write("\n");
        m_socket->flush();
        m_socket->waitForBytesWritten(200);
    }
    m_socket->disconnectFromHost();
}

void ClientWindow::onSocketError()
{
    // 服务器正常关闭连接时也会触发 error，交给 onDisconnected 处理即可
    if (m_socket->error() == QAbstractSocket::RemoteHostClosedError) {
        return;
    }
    const QString err = m_socket->errorString();
    m_stateLabel->setText(QStringLiteral("连接失败"));
    setConnectedUi(false);
    statusBar()->showMessage(QStringLiteral("连接异常：%1").arg(err));
    Logger::instance()->log(QStringLiteral("socket 错误：%1").arg(err), QStringLiteral("ERROR"));
    appendChat(QStringLiteral("<span style=\"color:#b0451c;\">[系统] 连接异常：%1</span>")
                   .arg(err.toHtmlEscaped()));
}

void ClientWindow::onDebugToggled(bool on)
{
    Logger::instance()->setVerbose(on);
    Logger::instance()->log(on ? QStringLiteral("调试模式已开启，收发报文将输出到聊天区")
                               : QStringLiteral("调试模式已关闭"),
                            QStringLiteral("DEBUG"));
}
