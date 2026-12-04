#ifndef SESSIONTASK_H
#define SESSIONTASK_H

#include <QByteArray>
#include <QString>
#include <QThread>

class QTcpSocket;

// 一个客户端连接对应一个 SessionTask：
// run() 在独立线程里跑事件循环，socket 的读写全部发生在本线程，
// 与界面之间用信号/队列调用通讯，跨线程不直接碰对方的对象。
class SessionTask : public QThread
{
    Q_OBJECT

public:
    explicit SessionTask(QTcpSocket *socket, int id, QObject *parent = nullptr);
    ~SessionTask() override;

    int id() const { return m_id; }
    QString name() const { return m_name; }
    void setName(const QString &name) { m_name = name; }
    QString peerAddress() const { return m_peer; }

signals:
    void sessionReady(SessionTask *task);
    void lineReceived(SessionTask *task, const QString &line);
    void sessionClosed(SessionTask *task);

public slots:
    // 这些槽通过 QMetaObject::invokeMethod 以队列方式调用，保证在连接线程里执行
    void writeLine(const QString &text);
    void shutdown();

protected:
    void run() override;

private slots:
    void onReadyRead();

private:
    void processBuffer();

    QTcpSocket *m_socket;
    QByteArray m_buffer;
    int m_id;
    QString m_name;
    QString m_peer;
    bool m_closing;
};

#endif // SESSIONTASK_H
