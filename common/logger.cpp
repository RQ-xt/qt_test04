#include "logger.h"

#include <QDateTime>
#include <QDir>
#include <QThread>

Logger::Logger(QObject *parent)
    : QObject(parent)
    , m_role(QStringLiteral("app"))
    , m_echo(false)
    , m_verbose(true)
    , m_ready(false)
{
}

Logger *Logger::instance()
{
    static Logger logger;
    return &logger;
}

void Logger::init(const QString &role)
{
    QMutexLocker locker(&m_mutex);
    m_role = role;

    QDir dir(QDir::currentPath());
    dir.mkpath(QStringLiteral("logs"));

    const QString stamp = QDateTime::currentDateTime().toString(QStringLiteral("yyyyMMdd_HHmmss"));
    QString safeRole = role;
    safeRole.replace(QLatin1Char('\\'), QLatin1Char('_'));
    safeRole.replace(QLatin1Char('/'), QLatin1Char('_'));
    m_path = dir.filePath(QStringLiteral("logs/%1_%2.log").arg(safeRole, stamp));

    m_file.setFileName(m_path);
    m_ready = m_file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
}

QString Logger::logFilePath() const
{
    return m_path;
}

void Logger::setEchoEnabled(bool on)
{
    m_echo = on;
}

bool Logger::echoEnabled() const
{
    return m_echo;
}

void Logger::setVerbose(bool on)
{
    m_verbose = on;
}

bool Logger::verbose() const
{
    return m_verbose;
}

QString Logger::compose(const QString &tag, const QString &message)
{
    const QDateTime now = QDateTime::currentDateTime();
    const QString time = now.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"))
                         + QStringLiteral(".%1").arg(now.time().msec(), 3, 10, QLatin1Char('0'));
    const quintptr tid = reinterpret_cast<quintptr>(QThread::currentThreadId());
    const QString threadName = QThread::currentThread()->objectName();
    const QString threadPart = threadName.isEmpty()
                                   ? QStringLiteral("T%1").arg(tid, 0, 16)
                                   : threadName;
    return QStringLiteral("[%1][%2][%3][%4] %5")
        .arg(time, m_role, threadPart, tag, message);
}

void Logger::log(const QString &message, const QString &tag)
{
    QString line;
    {
        QMutexLocker locker(&m_mutex);
        line = compose(tag, message);
        if (m_ready && m_file.isOpen()) {
            m_file.write(line.toUtf8());
            m_file.write("\n");
            m_file.flush();
        }
    }
    // 在锁外发信号：接收者可能在 GUI 线程排队处理，不会回锁本对象
    if (m_echo) {
        emit lineAdded(line);
    }
}

void Logger::debug(const QString &message)
{
    log(message, QStringLiteral("DEBUG"));
}
