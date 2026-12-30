#include "networkserver.h"

#include <QDebug>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>

NetworkServer::NetworkServer(QObject *parent)
    : QObject(parent)
{
    server = new QTcpServer(this);

    connect(server, &QTcpServer::newConnection,
            this, &NetworkServer::acceptConnection);
}

bool NetworkServer::startServer(quint16 port)
{
    if (server->isListening())
        return true;

    if (!server->listen(QHostAddress::Any, port))
    {
        qDebug() << "Server Error:"
                 << server->errorString();

        return false;
    }

    qDebug() << "TCP Server Started on Port:"
             << port;

    return true;
}

void NetworkServer::stopServer()
{
    for (QTcpSocket *client : clients)
    {
        client->disconnectFromHost();
    }

    clients.clear();
    receiveBuffers.clear();
    sessions.clear();

    server->close();

    qDebug() << "TCP Server Stopped";
}

void NetworkServer::acceptConnection()
{
    while (server->hasPendingConnections())
    {
        QTcpSocket *client =
            server->nextPendingConnection();

        clients.append(client);
        receiveBuffers.insert(client, QByteArray());

        connect(client, &QTcpSocket::readyRead,
                this, &NetworkServer::readClientData);

        connect(client, &QTcpSocket::disconnected,
                this, &NetworkServer::removeClient);

        emit clientConnected();

        qDebug() << "Client Connected:"
                 << client->peerAddress().toString();
    }
}

void NetworkServer::readClientData()
{
    QTcpSocket *client =
        qobject_cast<QTcpSocket*>(sender());

    if (!client)
        return;

    receiveBuffers[client].append(client->readAll());

    while (receiveBuffers[client].contains('\n'))
    {
        int index =
            receiveBuffers[client].indexOf('\n');

        QByteArray message =
            receiveBuffers[client].left(index);

        receiveBuffers[client].remove(0, index + 1);

        if (!message.trimmed().isEmpty())
        {
            processClientMessage(client, message);
        }
    }
}

void NetworkServer::processClientMessage(
    QTcpSocket *client,
    const QByteArray &message)
{
    QJsonParseError error;

    QJsonDocument document =
        QJsonDocument::fromJson(message, &error);

    if (error.error != QJsonParseError::NoError ||
        !document.isObject())
    {
        qDebug() << "Invalid client JSON";
        return;
    }

    QJsonObject object = document.object();

    QString type = object["type"].toString();

    if (type != "register")
        return;

    QString role =
        object["role"].toString().toLower();

    int id = object["id"].toInt(-1);

    if (role != "instructor" &&
        role != "driver" &&
        role != "customer")
    {
        qDebug() << "Invalid client role";
        return;
    }

    if (role != "instructor" && id < 1)
    {
        qDebug() << "Invalid client ID";
        return;
    }

    ClientSession session;

    session.role = role;
    session.id = id;
    session.registered = true;

    sessions[client] = session;

    qDebug() << "Client Registered:"
             << role << id;

    sendFilteredSnapshot(client);
}

void NetworkServer::broadcastMessage(
    const QString &message)
{
    latestSnapshot = message;

    for (QTcpSocket *client : clients)
    {
        if (sessions.contains(client) &&
            sessions[client].registered)
        {
            sendFilteredSnapshot(client);
        }
    }
}

void NetworkServer::sendFilteredSnapshot(
    QTcpSocket *client)
{
    if (!client ||
        client->state() != QAbstractSocket::ConnectedState)
    {
        return;
    }

    if (!sessions.contains(client))
        return;

    if (latestSnapshot.isEmpty())
        return;

    QJsonObject filtered =
        createFilteredSnapshot(sessions[client]);

    if (filtered.isEmpty())
        return;

    QJsonDocument document(filtered);

    QByteArray data =
        document.toJson(QJsonDocument::Compact);

    data.append('\n');

    client->write(data);
    client->flush();
}

QJsonObject NetworkServer::createFilteredSnapshot(
    const ClientSession &session) const
{
    QJsonParseError error;

    QJsonDocument document =
        QJsonDocument::fromJson(
            latestSnapshot.toUtf8(), &error);

    if (error.error != QJsonParseError::NoError ||
        !document.isObject())
    {
        return QJsonObject();
    }

    QJsonObject original = document.object();

    QJsonArray allDrivers =
        original["drivers"].toArray();

    QJsonArray allOrders =
        original["orders"].toArray();

    QJsonArray filteredDrivers;
    QJsonArray filteredOrders;

    if (session.role == "instructor")
    {
        original["role"] = "instructor";
        return original;
    }

    if (session.role == "driver")
    {
        for (int i = 0; i < allDrivers.size(); i++)
        {
            QJsonObject driver =
                allDrivers[i].toObject();

            if (driver["id"].toInt() == session.id)
            {
                filteredDrivers.append(driver);
            }
        }

        for (int i = 0; i < allOrders.size(); i++)
        {
            QJsonObject order =
                allOrders[i].toObject();

            if (order["assignedDriverId"].toInt()
                == session.id)
            {
                filteredOrders.append(order);
            }
        }
    }
    else if (session.role == "customer")
    {
        int assignedDriverId = -1;

        for (int i = 0; i < allOrders.size(); i++)
        {
            QJsonObject order =
                allOrders[i].toObject();

            if (order["customerId"].toInt() ==
                session.id)
            {
                filteredOrders.append(order);

                assignedDriverId =
                    order["assignedDriverId"].toInt();
            }
        }

        for (int i = 0; i < allDrivers.size(); i++)
        {
            QJsonObject driver =
                allDrivers[i].toObject();

            if (driver["id"].toInt() ==
                assignedDriverId)
            {
                filteredDrivers.append(driver);
            }
        }
    }

    QJsonObject result;

    result["role"] = session.role;
    result["drivers"] = filteredDrivers;
    result["orders"] = filteredOrders;

    return result;
}

void NetworkServer::removeClient()
{
    QTcpSocket *client =
        qobject_cast<QTcpSocket*>(sender());

    if (!client)
        return;

    clients.removeAll(client);
    receiveBuffers.remove(client);
    sessions.remove(client);

    emit clientDisconnected();

    qDebug() << "Client Disconnected";

    client->deleteLater();
}
