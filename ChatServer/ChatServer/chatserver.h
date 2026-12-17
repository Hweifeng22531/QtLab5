#ifndef CHATSERVER_H
#define CHATSERVER_H

#include <QTcpServer>
#include <QVector>
#include <QHash>
#include <QMutex>
#include <QJsonObject>

class ServerWorker;
class LogWorker;
class QThread;

class ChatServer : public QTcpServer
{
    Q_OBJECT
public:
    explicit ChatServer(QObject *parent = nullptr);
    ~ChatServer() override;

public slots:
    void stopServer();
    void broadcast(const QJsonObject &msg, ServerWorker *exclude = nullptr);

signals:
    void logMessage(const QString &msg);   // 给界面显示
    void rawLog(const QString &line);      // 内部：投递给日志线程

protected:
    void incomingConnection(qintptr socketDescriptor) override;

private slots:
    void onJsonReceived(ServerWorker *sender, const QJsonObject &doc);
    void onUserDisconnected(ServerWorker *sender);

private:
    void broadcastUserList();

    QVector<ServerWorker *> m_clients;              // 由 m_mutex 保护
    QHash<ServerWorker *, QThread *> m_threads;     // 每个连接一条线程
    QMutex m_mutex;
    LogWorker *m_logWorker = nullptr;
};

#endif // CHATSERVER_H
