
#include "networkclient.h"

#include <QDebug>

NetworkClient::NetworkClient(QObject *parent)
    : QObject(parent)
{
    socket = new QTcpSocket(this);

    connect(socket,
            &QTcpSocket::connected,
            this,
            &NetworkClient::connected);

    connect(socket,
            &QTcpSocket::disconnected,
            this,
            [this]()
    {
        receiveBuffer.clear();
        emit disconnected();
    });

    connect(socket,
            &QTcpSocket::readyRead,
            this,
            &NetworkClient::readServerData);
}

// CONNECT TO SERVER

void NetworkClient::connectToServer(
    const QString &host,
    quint16 port)
{
    if (socket->state() == QAbstractSocket::ConnectedState ||
        socket->state() == QAbstractSocket::ConnectingState)
    {
        return;
    }

    receiveBuffer.clear();

    qDebug() << "Connecting to server:"
             << host << port;

    socket->connectToHost(host, port);
}

// DISCONNECT FROM SERVER

void NetworkClient::disconnectFromServer()
{
    if (socket->state() != QAbstractSocket::UnconnectedState)
    {
        socket->disconnectFromHost();
    }
}

// SEND MESSAGE

void NetworkClient::sendMessage(
    const QString &message)
{
    if (socket->state() != QAbstractSocket::ConnectedState)
    {
        qDebug() << "Cannot send. Client is disconnected.";
        return;
    }

    QByteArray data = message.toUtf8();

    // Every JSON message ends with newline
    data.append('\n');

    socket->write(data);
    socket->flush();
}

// RECEIVE SERVER DATA

void NetworkClient::readServerData()
{
    receiveBuffer.append(socket->readAll());

    // Process complete newline-delimited messages
    while (true)
    {
        int newlineIndex = receiveBuffer.indexOf('\n');

        if (newlineIndex < 0)
            break;

        QByteArray message =
            receiveBuffer.left(newlineIndex);

        receiveBuffer.remove(0, newlineIndex + 1);

        message = message.trimmed();

        if (message.isEmpty())
            continue;

        QString receivedMessage =
            QString::fromUtf8(message);

        qDebug() << "Received from server:"
                 << receivedMessage;

        emit messageReceived(receivedMessage);
    }
}
