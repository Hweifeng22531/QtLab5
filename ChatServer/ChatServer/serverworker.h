#ifndef SERVERWORKER_H
#define SERVERWORKER_H

#include <QObject>
#include <QJsonObject>
#include <QTcpSocket>

class ServerWorker : public QObject
{
    Q_OBJECT
public:
    explicit ServerWorker(QObject *parent = nullptr);
    ~ServerWorker() override;

    QString userName() const { return m_userName; }
    void setUserName(const QString &name) { m_userName = name; }

public slots:
    void init(qintptr socketDescriptor);
    void sendJson(const QJsonObject &obj);

signals:
    void logMessage(const QString &msg);
    void jsonReceived(ServerWorker *sender, const QJsonObject &doc);
    void userDisconnected(ServerWorker *sender);

private slots:
    void onReadyRead();
    void onDisconnected();

private:
    QTcpSocket *m_socket = nullptr;
    QString m_userName;
};

#endif // SERVERWORKER_H
