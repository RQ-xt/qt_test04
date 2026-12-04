#include "sessiontask.h"

#include "logger.h"

#include <QEventLoop>
#include <QHostAddress>
#include <QTcpSocket>

SessionTask::SessionTask(QTcpSocket *socket, int id, QObject *parent)
    : QThread(parent)
    , m_socket(socket)
    , m_id(id)
    , m_closing(false)
{
    // socket 由 QTcpServer 在主线程创建，这里把它的归属线程改到本对象，
    // 之后所有 read/write 都只在本线程进行。
    m_socket->setParent(Q_NULLPTR);
    m_socket->moveToThread(this);
    m_peer = QStringLiteral("%1:%2")
                 .arg(m_socket->peerAddress().toString())
                 .arg(m_socket->peerPort());
    setObjectName(QStringLiteral("Client-%1").arg(id));
}

SessionTask::~SessionTask()
{
}

void SessionTask::run()
{
    QEventLoop loop;
    connect(m_socket, &QTcpSocket::readyRead, this, &SessionTask::onReadyRead,
            Qt::DirectConnection);
    connect(m_socket, &QTcpSocket::disconnected, &loop, &QEventLoop::quit,
            Qt::DirectConnection);

    emit sessionReady(this);
    Logger::instance()->log(QStringLiteral("会话 %1 线程启动，对端 %2").arg(m_id).arg(m_peer),
                            QStringLiteral("NET"));

    loop.exec();

    if (m_socket->state() != QAbstractSocket::UnconnectedState) {
        m_socket->disconnectFromHost();
        if (m_socket->state() != QAbstractSocket::UnconnectedState) {
            m_socket->waitForDisconnected(500);
        }
    }
    Logger::instance()->log(QStringLiteral("会话 %1 线程退出").arg(m_id), QStringLiteral("NET"));

    delete m_socket;
    m_socket = Q_NULLPTR;
    emit sessionClosed(this);
}

void SessionTask::onReadyRead()
{
    m_buffer += m_socket->readAll();
    processBuffer();
}

void SessionTask::processBuffer()
{
    while (true) {
        const int idx = m_buffer.indexOf('\n');
        if (idx < 0) {
            break;
        }
        const QString line = QString::fromUtf8(m_buffer.left(idx)).trimmed();
        m_buffer.remove(0, idx + 1);
        if (!line.isEmpty()) {
            emit lineReceived(this, line);
        }
    }
    // 防御：超长报文不让缓冲区无限增长
    if (m_buffer.size() > 64 * 1024) {
        m_buffer.clear();
    }
}

void SessionTask::writeLine(const QString &text)
{
    if (m_closing || m_socket == Q_NULLPTR) {
        return;
    }
    if (m_socket->state() != QAbstractSocket::ConnectedState) {
        return;
    }
    m_socket->write(text.toUtf8());
    m_socket->write("\n");
    m_socket->flush();
}

void SessionTask::shutdown()
{
    m_closing = true;
    if (m_socket != Q_NULLPTR) {
        m_socket->disconnectFromHost();
    }
}
