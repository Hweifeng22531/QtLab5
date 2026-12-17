#include "logworker.h"

#include <QFile>
#include <QDateTime>
#include <QTextStream>

LogWorker::LogWorker(QObject *parent)
    : QThread(parent)
{
}

LogWorker::~LogWorker()
{
    stop();
}

void LogWorker::enqueue(const QString &line)
{
    // 缓冲区满时不阻塞界面：最多等 100ms，等不到就丢弃
    if (!m_freeSlots.tryAcquire(1, 100)) {
        emit lineReady(QStringLiteral("【日志】缓冲区已满，丢弃一条日志"));
        return;
    }
    {
        QMutexLocker locker(&m_mutex);
        m_queue.enqueue(line);
    }
    m_usedSlots.release();
}

void LogWorker::stop()
{
    if (!isRunning())
        return;
    m_stop.store(true);
    m_usedSlots.release();               // 唤醒消费者
    wait(3000);
}

void LogWorker::run()
{
    QFile file(QStringLiteral("server.log"));
    if (!file.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text))
        emit lineReady(QStringLiteral("【日志】无法打开 server.log"));

    QTextStream out(&file);

    for (;;) {
        m_usedSlots.acquire();

        // 收到停止信号时，把队列里剩余的日志写完再退出
        if (m_stop.load()) {
            for (;;) {
                QString rest;
                {
                    QMutexLocker locker(&m_mutex);
                    if (m_queue.isEmpty())
                        break;
                    rest = m_queue.dequeue();
                }
                m_freeSlots.release();
                out << rest << '\n';
                out.flush();
                emit lineReady(rest);
            }
            break;
        }

        QString line;
        bool hasItem = false;
        {
            QMutexLocker locker(&m_mutex);
            if (!m_queue.isEmpty()) {
                line = m_queue.dequeue();
                hasItem = true;
            }
        }
        if (!hasItem) {
            m_freeSlots.release();
            continue;
        }
        m_freeSlots.release();           // 取走一条，归还一个空槽

        const QString stamped = QStringLiteral("[%1] %2")
                                    .arg(QDateTime::currentDateTime().toString(QStringLiteral("hh:mm:ss")), line);
        out << stamped << '\n';
        out.flush();
        emit lineReady(stamped);
    }

    file.close();
}
