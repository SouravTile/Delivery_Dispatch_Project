#ifndef TOWN_H
#define TOWN_H

#include <QVector>
#include <QPointF>
#include <QRectF>

enum class RoadType
{
    Street,
    Highway
};

struct RoadNode
{
    int id;
    QPointF position;
};

struct RoadEdge
{
    int fromNode;
    int toNode;

    double distance;

    RoadType type;

    bool isBlocked;
};

struct Building
{
    QRectF rect;
};

struct DeliveryHouse
{
    int id;
    int nodeId;
    QPointF position;
    bool hasOrder;
};

struct Warehouse
{
    int nodeId;
    QPointF position;
};

struct Town
{
    QVector<RoadNode> nodes;
    QVector<RoadEdge> roads;

    QVector<Building> buildings;
    QVector<DeliveryHouse> houses;

    Warehouse warehouse;
};

#endif
