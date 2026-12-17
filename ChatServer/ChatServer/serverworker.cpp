#include "serverworker.h"

#include <QDataStream>
#include <QJsonDocument>

ServerWorker::ServerWorker(QObject *parent)
    : QObject(parent)
{
}

ServerWorker::~ServerWorker() = default;

// 该函数由 ChatServer 通过队列连接投递到 worker 自己的线程里执行，
// 所以 socket 的创建、读写都发生在 worker 线程，不会和 GUI 线程抢。
void ServerWorker::init(qintptr socketDescriptor)
{
    m_socket = new QTcpSocket(this);
    if (!m_socket->setSocketDescriptor(socketDescriptor)) {
        emit logMessage(QStringLiteral("socket 初始化失败"));
        emit userDisconnected(this);
        return;
    }
    connect(m_socket, &QTcpSocket::readyRead, this, &ServerWorker::onReadyRead);
    connect(m_socket, &QTcpSocket::disconnected, this, &ServerWorker::onDisconnected);
    emit logMessage(QStringLiteral("socket 已就绪，等待数据"));
}

void ServerWorker::onReadyRead()
{
    QByteArray jsonData;
    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_5_12);

    // 事务循环：一次读一整帧，半包就回滚等待下次 readyRead
    for (;;) {
        stream.startTransaction();
        stream >> jsonData;
        if (!stream.commitTransaction())
            break;

        const QJsonDocument doc = QJsonDocument::fromJson(jsonData);
        if (!doc.isObject())
            continue;
        emit jsonReceived(this, doc.object());
    }
}

void ServerWorker::sendJson(const QJsonObject &obj)
{
    if (!m_socket || m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_5_12);
    stream << QJsonDocument(obj).toJson(QJsonDocument::Compact);
}

void ServerWorker::onDisconnected()
{
    emit logMessage(QStringLiteral("socket 断开了"));
    emit userDisconnected(this);
}
