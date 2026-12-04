#include "serverwindow.h"

#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QStatusBar>
#include <QVBoxLayout>
#include <QSplitter>

ServerWindow::ServerWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_portBox(Q_NULLPTR)
    , m_startButton(Q_NULLPTR)
    , m_stopButton(Q_NULLPTR)
    , m_stateLabel(Q_NULLPTR)
    , m_userList(Q_NULLPTR)
    , m_logView(Q_NULLPTR)
    , m_summaryLabel(Q_NULLPTR)
{
    buildUi();
    applyStyle();
    setWindowTitle(QStringLiteral("聊天室服务器 - 多线程版"));
    resize(900, 640);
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

    QLabel *stateCaption = new QLabel(QStringLiteral("运行状态"), controlBox);
    m_stateLabel = new QLabel(QStringLiteral("未启动"), controlBox);
    m_stateLabel->setObjectName(QStringLiteral("stateLabel"));

    controlLayout->addWidget(portCaption);
    controlLayout->addWidget(m_portBox);
    controlLayout->addSpacing(6);
    controlLayout->addWidget(m_startButton);
    controlLayout->addWidget(m_stopButton);
    controlLayout->addStretch(1);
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
    logLayout->addWidget(m_logView);
    splitter->addWidget(logBox);

    splitter->setStretchFactor(0, 1);
    splitter->setStretchFactor(1, 3);
    root->addWidget(splitter, 1);

    setCentralWidget(central);

    m_summaryLabel = new QLabel(QStringLiteral("客户端连接数 0    线程池 0 / 8"), this);
    statusBar()->addPermanentWidget(m_summaryLabel);
    statusBar()->showMessage(QStringLiteral("就绪"));
}

void ServerWindow::applyStyle()
{
    setStyleSheet(QStringLiteral(
        "QMainWindow { background: #f4f6fa; }"
        "QGroupBox { background: #ffffff; border: 1px solid #d8dee9; border-radius: 6px;"
        "  margin-top: 17px; padding: 10px 10px 8px 10px; font-weight: bold; color: #33415c; }"
        "QGroupBox::title { subcontrol-origin: margin; subcontrol-position: top left;"
        "  left: 10px; padding: 0 6px; }"
        "QPushButton { background: #ffffff; border: 1px solid #c3cbd8; border-radius: 4px;"
        "  padding: 5px 16px; color: #2b3648; }"
        "QPushButton:hover { background: #eaf1ff; border-color: #2d6cdf; }"
        "QPushButton:disabled { color: #9aa4b2; background: #f2f4f7; border-color: #dde3ec; }"
        "#primaryButton { background: #2d6cdf; border-color: #2d6cdf; color: #ffffff; }"
        "#primaryButton:hover { background: #3a7bec; }"
        "#stateLabel { color: #b0451c; font-weight: bold; }"
        "QPlainTextEdit { border: 1px solid #d8dee9; border-radius: 4px;"
        "  background: #fbfcfe; font-family: Consolas; font-size: 9pt; }"
        "QListWidget { border: 1px solid #d8dee9; border-radius: 4px; background: #fbfcfe; }"
        "QSpinBox { border: 1px solid #c3cbd8; border-radius: 4px; padding: 2px 2px; background: #ffffff; }"
        ));
    m_startButton->setObjectName(QStringLiteral("primaryButton"));
}
