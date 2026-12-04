#ifndef FUNCTIONJOB_H
#define FUNCTIONJOB_H

#include <QRunnable>
#include <functional>

// 把一段耗时/待并行的逻辑丢进 QThreadPool 执行的小包装
class FunctionJob : public QRunnable
{
public:
    explicit FunctionJob(const std::function<void()> &fn) : m_fn(fn)
    {
        setAutoDelete(true);
    }

    void run() override
    {
        if (m_fn) {
            m_fn();
        }
    }

private:
    std::function<void()> m_fn;
};

#endif // FUNCTIONJOB_H
