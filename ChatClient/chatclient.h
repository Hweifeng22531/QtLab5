#ifndef CHATCLIENT_H
#define CHATCLIENT_H

#include <QObject>
#include <QJsonObject>
#include <QTcpSocket>
#include <QHostAddress>

class ChatClient : public QObject
{
    Q_OBJECT
public:
    explicit ChatClient(QObject *parent = nullptr);

    void connectToServer(const QHostAddress &address, quint16 port);
    void disconnectFromHost();

public slots:
    void sendJson(const QJsonObject &obj);
    void sendMessage(const QString &text, const QString &type);

signals:
    void connected();
    void disconnected();
    void jsonReceived(const QJsonObject &doc);
    void errorOccurred(const QString &msg);

private slots:
    void onReadyRead();

private:
    QTcpSocket *m_socket;
};

#endif // CHATCLIENT_H
