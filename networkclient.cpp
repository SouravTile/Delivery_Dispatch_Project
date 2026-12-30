
#include "networkclient.h"

#include <QDebug>

NetworkClient::NetworkClient(QObject *parent)
    : QObject(parent),
      serverHost("127.0.0.1"),
      serverPort(45454),
      manualDisconnect(false)
{
    socket = new QTcpSocket(this);

    reconnectTimer = new QTimer(this);
    reconnectTimer->setInterval(3000);

    reconnectTimer->setSingleShot(true);

    connect(socket, &QTcpSocket::connected,
            this, [this]()
    {
        reconnectTimer->stop();
        receiveBuffer.clear();

        qDebug() << "Connected to server";

        emit connected();
    });

    connect(socket, &QTcpSocket::disconnected,
            this, [this]()
    {
        receiveBuffer.clear();

        qDebug() << "Disconnected from server";

        emit disconnected();

        if (!manualDisconnect)
        {
            qDebug() << "Reconnecting in 3 seconds...";
            reconnectTimer->start();
        }
    });

    connect(socket, &QTcpSocket::readyRead,
            this, &NetworkClient::readServerData);

    connect(reconnectTimer, &QTimer::timeout,
            this, &NetworkClient::reconnectToServer);

    connect(
        socket,
        QOverload<QAbstractSocket::SocketError>::of(
            &QTcpSocket::error),
        this,
        [this](QAbstractSocket::SocketError error)
    {
        qDebug() << "TCP Socket Error:"
                 << socket->errorString();

        Q_UNUSED(error);

        if (!manualDisconnect &&
            socket->state() == QAbstractSocket::UnconnectedState)
        {
            if (!reconnectTimer->isActive())
                reconnectTimer->start();
        }
    });
}


// Connect to Server
void NetworkClient::connectToServer(
    const QString &host,
    quint16 port)
{
    serverHost = host;
    serverPort = port;

    manualDisconnect = false;

    reconnectTimer->stop();

    if (socket->state() != QAbstractSocket::UnconnectedState)
        return;

    receiveBuffer.clear();

    qDebug() << "Connecting to server:"
             << serverHost << serverPort;

    socket->connectToHost(serverHost, serverPort);
}


// Disconnect from Server
void NetworkClient::disconnectFromServer()
{
    manualDisconnect = true;

    reconnectTimer->stop();

    if (socket->state() == QAbstractSocket::UnconnectedState)
        return;

    socket->disconnectFromHost();
}


// Automatic Reconnection
void NetworkClient::reconnectToServer()
{
    if (manualDisconnect)
        return;

    if (socket->state() != QAbstractSocket::UnconnectedState)
        return;

    qDebug() << "Attempting to reconnect...";

    socket->connectToHost(serverHost, serverPort);
}


// Send Message
void NetworkClient::sendMessage(
    const QString &message)
{
    if (socket->state() !=
        QAbstractSocket::ConnectedState)
    {
        qDebug() << "Client is not connected";
        return;
    }

    QByteArray data = message.toUtf8();
    data.append('\n');

    socket->write(data);
    socket->flush();
}


// Read Server Data
void NetworkClient::readServerData()
{
    receiveBuffer.append(socket->readAll());

    while (receiveBuffer.contains('\n'))
    {
        int index = receiveBuffer.indexOf('\n');

        QByteArray message =
            receiveBuffer.left(index);

        receiveBuffer.remove(0, index + 1);

        message = message.trimmed();

        if (message.isEmpty())
            continue;

        QString jsonMessage =
            QString::fromUtf8(message);

        qDebug().noquote()
            << "Live Simulation Update:"
            << jsonMessage;

        emit messageReceived(jsonMessage);
    }
}
