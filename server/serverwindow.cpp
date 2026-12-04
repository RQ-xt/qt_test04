#include "serverwindow.h"

#include "logger.h"

#include <QCheckBox>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QList>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QSplitter>
#include <QStatusBar>
#include <QVBoxLayout>

ServerWindow::ServerWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_portBox(Q_NULLPTR)
    , m_startButton(Q_NULLPTR)
    , m_stopButton(Q_NULLPTR)
    , m_debugCheck(Q_NULLPTR)
    , m_stateLabel(Q_NULLPTR)
    , m_userList(Q_NULLPTR)
    , m_logView(Q_NULLPTR)
    , m_summaryLabel(Q_NULLPTR)
{
    buildUi();
    applyStyle();
    setupLogging();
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

    QGroupBox *userBox = new QGroupBox(QStringLiteral("在线用户 (0)"), splitter);
    QVBoxLayout *userLayout = new QVBoxLayout(userBox);
    userLayout->setContentsMargins(0, 0, 0, 0);
    m_userList = new QListWidget(userBox);
    userLayout->addWidget(m_userList);
    splitter->addWidget(userBox);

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

    m_summaryLabel = new QLabel(QStringLiteral("客户端连接数 0    线程池 0 / 8"), this);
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

void ServerWindow::appendLog(const QString &line)
{
    m_logView->appendPlainText(line);
}

void ServerWindow::onStartClicked()
{
    Logger::instance()->log(QStringLiteral("槽 onStartClicked 被触发：界面已连通，监听逻辑在步骤3接入"),
                            QStringLiteral("SLOT"));
    statusBar()->showMessage(QStringLiteral("启动服务：槽函数原型已连通，端口监听待接入"));
}

void ServerWindow::onStopClicked()
{
    Logger::instance()->log(QStringLiteral("槽 onStopClicked 被触发：当前没有运行中的服务"),
                            QStringLiteral("SLOT"));
    statusBar()->showMessage(QStringLiteral("停止服务：槽函数原型已连通"));
}

void ServerWindow::onDebugToggled(bool on)
{
    Logger::instance()->setVerbose(on);
    Logger::instance()->log(on ? QStringLiteral("调试模式已开启，将输出收发报文")
                               : QStringLiteral("调试模式已关闭"),
                            QStringLiteral("DEBUG"));
}
