
#ifndef NETWORKCLIENT_H
#define NETWORKCLIENT_H

#include <QObject>
#include <QTcpSocket>
#include <QTimer>
#include <QByteArray>
#include <QString>

class NetworkClient : public QObject
{
    Q_OBJECT

public:
    explicit NetworkClient(QObject *parent = nullptr);

    void connectToServer(
        const QString &host = "127.0.0.1",
        quint16 port = 45454);

    void disconnectFromServer();

    void sendMessage(const QString &message);

signals:
    void connected();
    void disconnected();
    void messageReceived(const QString &message);

private slots:
    void readServerData();
    void reconnectToServer();

private:
    QTcpSocket *socket;
    QTimer *reconnectTimer;

    QByteArray receiveBuffer;

    QString serverHost;
    quint16 serverPort;

    bool manualDisconnect;
};

#endif
