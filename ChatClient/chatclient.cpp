#include "chatclient.h"

#include <QDataStream>
#include <QJsonDocument>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
{
    connect(m_socket, &QTcpSocket::connected, this, &ChatClient::connected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ChatClient::disconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(m_socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
        emit errorOccurred(m_socket->errorString());
    });
}

void ChatClient::connectToServer(const QHostAddress &address, quint16 port)
{
    // 没清掉上一次的连接状态时，Qt 会刷屏
    // "connectToHost() called when already looking up or connecting"
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->abort();
    m_socket->connectToHost(address, port);
}

void ChatClient::disconnectFromHost()
{
    if (m_socket->state() != QAbstractSocket::UnconnectedState)
        m_socket->disconnectFromHost();
}

void ChatClient::onReadyRead()
{
    QByteArray jsonData;
    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_5_12);

    for (;;) {
        stream.startTransaction();
        stream >> jsonData;
        if (!stream.commitTransaction())
            break;

        const QJsonDocument doc = QJsonDocument::fromJson(jsonData);
        if (!doc.isObject())
            continue;
        emit jsonReceived(doc.object());
    }
}

void ChatClient::sendJson(const QJsonObject &obj)
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;

    QDataStream stream(m_socket);
    stream.setVersion(QDataStream::Qt_5_12);
    stream << QJsonDocument(obj).toJson(QJsonDocument::Compact);
}

void ChatClient::sendMessage(const QString &text, const QString &type)
{
    if (text.isEmpty())
        return;

    QJsonObject message;
    message[QStringLiteral("type")] = type;
    message[QStringLiteral("text")] = text;
    sendJson(message);
}
