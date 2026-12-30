
#include "simulationengine.h"

#include <QLineF>
#include <QDebug>

SimulationEngine::SimulationEngine(QObject *parent)
    : QObject(parent)
{
    timer.setInterval(50);

    connect(&timer, &QTimer::timeout,
            this, &SimulationEngine::updateSimulation);
}


// Start Simulation
void SimulationEngine::startSimulation(
    const Town &newTown,
    const QVector<Driver> &newDrivers,
    const QVector<Order> &newOrders,
    const QVector<DriverRoute> &newRoutes)
{
    stopSimulation();

    town = newTown;
    drivers = newDrivers;
    orders = newOrders;
    routes = newRoutes;

    routeIndexes.clear();

    for (Driver &driver : drivers)
    {
        driver.currentNode = town.warehouse.nodeId;
        driver.position = town.warehouse.position;

        routeIndexes.append(1);
    }

    timer.start();
}


// Stop Simulation
void SimulationEngine::stopSimulation()
{
    timer.stop();
}


// Get Drivers
const QVector<Driver> &SimulationEngine::getDrivers() const
{
    return drivers;
}


// Get Orders
const QVector<Order> &SimulationEngine::getOrders() const
{
    return orders;
}


// Update Simulation
void SimulationEngine::updateSimulation()
{
    bool active = false;

    for (int i = 0; i < drivers.size(); i++)
    {
        if (drivers[i].status == DriverStatus::Completed)
            continue;

        moveDriver(i);

        if (drivers[i].status != DriverStatus::Completed)
            active = true;
    }

    emit simulationUpdated();

    if (!active)
        timer.stop();
}


// Move Driver
void SimulationEngine::moveDriver(int driverIndex)
{
    if (driverIndex < 0 || driverIndex >= drivers.size())
        return;

    Driver &driver = drivers[driverIndex];

    // Find driver's planned route
    const DriverRoute *driverRoute = nullptr;

    for (const DriverRoute &route : routes)
    {
        if (route.driverId == driver.id)
        {
            driverRoute = &route;
            break;
        }
    }

    if (!driverRoute ||
        routeIndexes[driverIndex] >= driverRoute->routeNodes.size())
    {
        driver.status = DriverStatus::Completed;
        return;
    }

    int nextNode =
        driverRoute->routeNodes[routeIndexes[driverIndex]];

    QPointF target =
        town.nodes[nextNode].position;

    double speed = driver.streetSpeed;

    // Find connecting road
    for (const RoadEdge &road : town.roads)
    {
        bool connected =
            (road.fromNode == driver.currentNode &&
             road.toNode == nextNode) ||
            (road.toNode == driver.currentNode &&
             road.fromNode == nextNode);

        if (connected)
        {
            if (road.type == RoadType::Highway)
                speed = driver.highwaySpeed;

            break;
        }
    }

    QLineF line(driver.position, target);

    double distance = line.length();
    double movement = speed * 0.05;

    if (distance <= movement || distance == 0.0)
    {
        driver.position = target;
        driver.currentNode = nextNode;

        routeIndexes[driverIndex]++;

        // Check delivery at current node
        checkDelivery(driverIndex);

        if (routeIndexes[driverIndex] >=
            driverRoute->routeNodes.size())
        {
            driver.status = DriverStatus::Completed;
        }
        else
        {
            driver.status = DriverStatus::Delivering;
        }
    }
    else
    {
        double ratio = movement / distance;

        driver.position = QPointF(
            driver.position.x() +
                (target.x() - driver.position.x()) * ratio,

            driver.position.y() +
                (target.y() - driver.position.y()) * ratio
        );

        driver.status = DriverStatus::Delivering;
    }
}


// Check Delivery
void SimulationEngine::checkDelivery(int driverIndex)
{
    if (driverIndex < 0 || driverIndex >= drivers.size())
        return;

    const Driver &driver = drivers[driverIndex];

    for (Order &order : orders)
    {
        if (order.assignedDriverId == driver.id &&
            order.deliveryNode == driver.currentNode &&
            order.status == OrderStatus::Assigned)
        {
            // Update order status
            order.status = OrderStatus::Delivered;

            // Send delivery notification
            emit orderDelivered(
                order.orderId,
                order.houseId,
                driver.id
            );

            qDebug() << "DELIVERY COMPLETED!"
                     << "Order:" << order.orderId
                     << "House:" << order.houseId
                     << "Driver:" << driver.id;
        }
    }
}
