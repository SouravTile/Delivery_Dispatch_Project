#ifndef DRIVER_H
#define DRIVER_H

#include <QString>
#include <QVector>
#include <QPointF>

enum class VehicleType
{
    Walking,
    TwoWheeler,
    Truck
};

enum class DriverStatus
{
    Available,
    Delivering,
    Completed
};

struct Driver
{
    int id;
    QString name;

    VehicleType vehicleType;
    DriverStatus status;

    int currentNode;
    int maxCapacity;

    double streetSpeed;
    double highwaySpeed;
    double runningCostPerKm;

    bool canUseHighway;
    QPointF position;

};
QVector<Driver> createDrivers(int warehouseNode);
#endif

