#include "clientwindow.h"

#include "logger.h"

#include <QCheckBox>
#include <QComboBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QList>
#include <QListWidget>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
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
    , m_userList(Q_NULLPTR)
    , m_chatView(Q_NULLPTR)
    , m_targetBox(Q_NULLPTR)
    , m_inputEdit(Q_NULLPTR)
    , m_sendButton(Q_NULLPTR)
{
    buildUi();
    applyStyle();
    setupLogging();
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

    QGroupBox *userBox = new QGroupBox(QStringLiteral("在线用户 (0)"), splitter);
    QVBoxLayout *userLayout = new QVBoxLayout(userBox);
    userLayout->setContentsMargins(0, 0, 0, 0);
    m_userList = new QListWidget(userBox);
    userLayout->addWidget(m_userList);
    splitter->addWidget(userBox);

    QGroupBox *chatBox = new QGroupBox(QStringLiteral("聊天记录"), splitter);
    QVBoxLayout *chatLayout = new QVBoxLayout(chatBox);
    chatLayout->setContentsMargins(0, 0, 0, 0);
    chatLayout->setSpacing(8);
    m_chatView = new QTextBrowser(chatBox);
    chatLayout->addWidget(m_chatView, 1);

    QHBoxLayout *sendLayout = new QHBoxLayout();
    sendLayout->setSpacing(8);
    sendLayout->addWidget(new QLabel(QStringLiteral("发送给"), chatBox));
    m_targetBox = new QComboBox(chatBox);
    m_targetBox->addItem(QStringLiteral("所有人"));
    m_targetBox->setFixedWidth(130);
    m_targetBox->setFixedHeight(32);
    sendLayout->addWidget(m_targetBox);
    m_inputEdit = new QLineEdit(chatBox);
    m_inputEdit->setPlaceholderText(QStringLiteral("输入消息，回车或点击发送"));
    m_inputEdit->setFixedHeight(32);
    sendLayout->addWidget(m_inputEdit, 1);
    m_sendButton = new QPushButton(QStringLiteral("发送"), chatBox);
    m_sendButton->setFixedHeight(32);
    sendLayout->addWidget(m_sendButton);
    chatLayout->addLayout(sendLayout);
    splitter->addWidget(chatBox);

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
        "QLineEdit, QSpinBox, QComboBox { border: 1px solid #c3cbd8; border-radius: 4px;"
        "  padding: 3px 4px; background: #ffffff; }"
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

void ClientWindow::appendChat(const QString &html)
{
    m_chatView->append(html);
}

void ClientWindow::appendDebugLine(const QString &line)
{
    if (!m_debugCheck->isChecked()) {
        return;
    }
    appendChat(QStringLiteral("<span style=\"color:#8b95a5;font-size:9pt;\">%1</span>")
                   .arg(line.toHtmlEscaped()));
}

void ClientWindow::onConnectClicked()
{
    Logger::instance()->log(QStringLiteral("槽 onConnectClicked 被触发：连接逻辑在步骤4接入"),
                            QStringLiteral("SLOT"));
    statusBar()->showMessage(QStringLiteral("连接：槽函数原型已连通，socket 逻辑待接入"));
}

void ClientWindow::onDisconnectClicked()
{
    Logger::instance()->log(QStringLiteral("槽 onDisconnectClicked 被触发：当前未建立连接"),
                            QStringLiteral("SLOT"));
    statusBar()->showMessage(QStringLiteral("断开：槽函数原型已连通"));
}

void ClientWindow::onSendClicked()
{
    Logger::instance()->log(QStringLiteral("槽 onSendClicked 被触发：消息发送在步骤4接入"),
                            QStringLiteral("SLOT"));
    statusBar()->showMessage(QStringLiteral("发送：槽函数原型已连通"));
}

void ClientWindow::onDebugToggled(bool on)
{
    Logger::instance()->setVerbose(on);
    Logger::instance()->log(on ? QStringLiteral("调试模式已开启，收发报文将输出到聊天区")
                               : QStringLiteral("调试模式已关闭"),
                            QStringLiteral("DEBUG"));
}
