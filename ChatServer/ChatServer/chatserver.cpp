#include "chatserver.h"
#include "serverworker.h"
#include "logworker.h"

#include <QThread>
#include <QJsonArray>
#include <QJsonDocument>
#include <QMutexLocker>

ChatServer::ChatServer(QObject *parent)
    : QTcpServer(parent)
{
    // 跨线程传 ServerWorker* 必须先注册元类型，否则队列连接会报
    // "Cannot queue arguments of type 'ServerWorker*'"
    qRegisterMetaType<ServerWorker *>("ServerWorker*");

    // 日志生产者-消费者：rawLog -> 队列线程 -> 写文件 + 回显界面
    m_logWorker = new LogWorker(this);
    connect(this, &ChatServer::rawLog, m_logWorker, &LogWorker::enqueue, Qt::QueuedConnection);
    connect(m_logWorker, &LogWorker::lineReady, this, &ChatServer::logMessage, Qt::QueuedConnection);
    m_logWorker->start();
}

ChatServer::~ChatServer()
{
    if (m_logWorker) {
        m_logWorker->stop();
    }
}

void ChatServer::incomingConnection(qintptr socketDescriptor)
{
    auto *worker = new ServerWorker;          // 不设 parent，后面要 moveToThread
    auto *thread = new QThread(this);
    worker->moveToThread(thread);

    // 队列连接：worker 线程里的信号自动排到主线程处理
    connect(thread, &QThread::finished, worker, &QObject::deleteLater);
    connect(worker, &ServerWorker::logMessage, this, &ChatServer::rawLog, Qt::QueuedConnection);
    connect(worker, &ServerWorker::jsonReceived, this, &ChatServer::onJsonReceived, Qt::QueuedConnection);
    connect(worker, &ServerWorker::userDisconnected, this, &ChatServer::onUserDisconnected, Qt::QueuedConnection);

    thread->start();

    // socket 必须在 worker 所属线程里创建
    QMetaObject::invokeMethod(worker, [worker, socketDescriptor]() {
        worker->init(socketDescriptor);
    }, Qt::QueuedConnection);

    {
        QMutexLocker locker(&m_mutex);
        m_clients.append(worker);
        m_threads.insert(worker, thread);
    }
    emit rawLog(QStringLiteral("新的用户连接上了"));
}

void ChatServer::onJsonReceived(ServerWorker *sender, const QJsonObject &doc)
{
    const QString type = doc.value(QStringLiteral("type")).toString();
    emit rawLog(QStringLiteral("收到 JSON：")
                + QString::fromUtf8(QJsonDocument(doc).toJson(QJsonDocument::Compact)));

    if (type.compare(QStringLiteral("message"), Qt::CaseInsensitive) == 0) {
        QJsonObject msg = doc;
        msg[QStringLiteral("sender")] = sender->userName();
        broadcast(msg, sender);
    } else if (type.compare(QStringLiteral("login"), Qt::CaseInsensitive) == 0) {
        const QString name = doc.value(QStringLiteral("text")).toString().trimmed();
        if (name.isEmpty())
            return;

        sender->setUserName(name);
        emit rawLog(QStringLiteral("用户登录：") + name);

        QJsonObject newUser{{QStringLiteral("type"), QStringLiteral("newuser")},
                            {QStringLiteral("username"), name}};
        broadcast(newUser, sender);
        broadcastUserList();                  // 给所有人刷新一份完整列表
    }
}

void ChatServer::broadcast(const QJsonObject &msg, ServerWorker *exclude)
{
    QVector<ServerWorker *> targets;
    {
        QMutexLocker locker(&m_mutex);        // 锁内只拷贝列表，不做 IO
        targets = m_clients;
    }

    for (ServerWorker *w : targets) {
        if (w == exclude)
            continue;
        // 把写操作投递到对方线程执行，绝不在本线程直接写别人的 socket
        QMetaObject::invokeMethod(w, [w, msg]() {
            w->sendJson(msg);
        }, Qt::QueuedConnection);
    }
}

void ChatServer::broadcastUserList()
{
    QJsonArray arr;
    {
        QMutexLocker locker(&m_mutex);
        for (ServerWorker *w : m_clients) {
            if (!w->userName().isEmpty())
                arr.append(w->userName());
        }
    }

    QJsonObject obj{{QStringLiteral("type"), QStringLiteral("userlist")},
                    {QStringLiteral("userlist"), arr}};
    broadcast(obj, nullptr);
}

void ChatServer::onUserDisconnected(ServerWorker *sender)
{
    QString name;
    QThread *thread = nullptr;
    {
        QMutexLocker locker(&m_mutex);
        // removeOne 返回 false 说明已经处理过：断线信号可能来两次，
        // 这里顺便解决"重复删除/指针悬空"
        if (!m_clients.removeOne(sender))
            return;
        name = sender->userName();
        thread = m_threads.take(sender);
    }

    if (!name.isEmpty()) {
        QJsonObject leave{{QStringLiteral("type"), QStringLiteral("remove")},
                          {QStringLiteral("username"), name}};
        broadcast(leave, sender);
        broadcastUserList();
        emit rawLog(QStringLiteral("用户离开：") + name);
    }

    if (thread) {
        connect(thread, &QThread::finished, thread, &QObject::deleteLater);
        thread->quit();
    }
}

void ChatServer::stopServer()
{
    close();                                  // 不再接受新连接

    QHash<ServerWorker *, QThread *> threads;
    {
        QMutexLocker locker(&m_mutex);
        threads = m_threads;
        m_threads.clear();
        m_clients.clear();
    }

    for (QThread *t : threads) {
        t->quit();
        t->wait(2000);
    }
    emit rawLog(QStringLiteral("服务器已停止"));
}
