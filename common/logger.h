#ifndef LOGGER_H
#define LOGGER_H

#include <QFile>
#include <QMutex>
#include <QObject>
#include <QString>

// 统一的日志与调试输出。
// 每个进程一个实例：写文件 + 通过信号把同一行内容送到界面。
// 所有接口线程安全，工作线程可以直接调用 log()，
// 界面收到的 lineAdded 由 Qt 自动排到 GUI 线程执行（跨线程队列连接）。
class Logger : public QObject
{
    Q_OBJECT

public:
    static Logger *instance();

    // role 用于日志文件名与每行前缀，例如 server / client-张三
    void init(const QString &role);

    void log(const QString &message, const QString &tag = QStringLiteral("INFO"));
    void debug(const QString &message);

    QString logFilePath() const;
    void setEchoEnabled(bool on);
    bool echoEnabled() const;
    void setVerbose(bool on);
    bool verbose() const;

signals:
    void lineAdded(const QString &line);

private:
    explicit Logger(QObject *parent = nullptr);
    QString compose(const QString &tag, const QString &message);

    QMutex m_mutex;
    QFile m_file;
    QString m_path;
    QString m_role;
    bool m_echo;
    bool m_verbose;
    bool m_ready;
};

#endif // LOGGER_H
