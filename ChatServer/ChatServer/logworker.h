#ifndef LOGWORKER_H
#define LOGWORKER_H

#include <QThread>
#include <QSemaphore>
#include <QMutex>
#include <QQueue>
#include <QString>
#include <atomic>

// 日志的生产者-消费者：GUI/worker 线程负责 enqueue（生产），
// 本类自己的线程负责取出并写文件（消费），用两个信号量控制缓冲区。
class LogWorker : public QThread
{
    Q_OBJECT
public:
    explicit LogWorker(QObject *parent = nullptr);
    ~LogWorker() override;

    void enqueue(const QString &line);   // 生产者调用，不阻塞界面
    void stop();

signals:
    void lineReady(const QString &line); // 交给界面显示

protected:
    void run() override;

private:
    static const int kBufferSize = 64;

    QSemaphore m_freeSlots{kBufferSize};  // 空槽数量
    QSemaphore m_usedSlots{0};            // 已有日志数量
    QMutex m_mutex;
    QQueue<QString> m_queue;
    std::atomic<bool> m_stop{false};
};

#endif // LOGWORKER_H
