
#ifndef NETWORKSERVER_H
#define NETWORKSERVER_H

#include <QObject>
#include <QTcpServer>
#include <QTcpSocket>
#include <QList>
#include <QHash>
#include <QByteArray>
#include <QString>

class QJsonObject;

class NetworkServer : public QObject
{
    Q_OBJECT

public:
    explicit NetworkServer(QObject *parent = nullptr);

    bool startServer(quint16 port = 45454);
    void stopServer();

    void broadcastMessage(const QString &message);

signals:
    void clientConnected();
    void clientDisconnected();
    void messageReceived(const QString &message);

private slots:
    void acceptConnection();
    void readClientData();
    void removeClient();

private:
    struct ClientSession
    {
        QString role;
        int id;
        bool registered;

        ClientSession()
            : id(-1), registered(false)
        {
        }
    };

    QTcpServer *server;

    QList<QTcpSocket*> clients;
    QHash<QTcpSocket*, QByteArray> receiveBuffers;
    QHash<QTcpSocket*, ClientSession> sessions;

    QString latestSnapshot;

    void processClientMessage(
        QTcpSocket *client,
        const QByteArray &message);

    void sendFilteredSnapshot(
        QTcpSocket *client);

    QJsonObject createFilteredSnapshot(
        const ClientSession &session) const;
};

#endif
