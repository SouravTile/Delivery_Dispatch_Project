#ifndef SIMULATIONENGINE_H
#define SIMULATIONENGINE_H

#include <QObject>
#include <QTimer>

#include "town.h"
#include "driver.h"
#include "order.h"
#include "routeplanner.h"

class SimulationEngine : public QObject
{
    Q_OBJECT

public:
    explicit SimulationEngine(QObject *parent = nullptr);

    void startSimulation(
        const Town &town,
        const QVector<Driver> &drivers,
        const QVector<Order> &orders,
        const QVector<DriverRoute> &routes
    );

    void stopSimulation();

    const QVector<Driver> &getDrivers() const;
    const QVector<Order> &getOrders() const;

signals:
    void simulationUpdated();
    void orderDelivered(int orderId, int houseId, int driverId);

private slots:
    void updateSimulation();

private:
    Town town;
    QVector<Driver> drivers;
    QVector<Order> orders;
    QVector<DriverRoute> routes;

    QVector<int> routeIndexes;

    QTimer timer;

    void moveDriver(int driverIndex);
    void checkDelivery(int driverIndex);
};

#endif
