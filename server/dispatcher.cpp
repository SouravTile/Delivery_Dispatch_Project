
#include "dispatcher.h"

#include <QDebug>
#include <limits>

// Calculate distance from a path
static double calculateDistance(
    const Town &town,
    const QVector<int> &path)
{
    double distance = 0.0;

    for (int i = 0; i < path.size() - 1; i++)
    {
        int from = path[i];
        int to = path[i + 1];

        for (const RoadEdge &road : town.roads)
        {
            if ((road.fromNode == from &&
                 road.toNode == to) ||
                (road.fromNode == to &&
                 road.toNode == from))
            {
                distance += road.distance;
                break;
            }
        }
    }

    return distance;
}

// Find the best available driver for an order
static int findBestDriver(
    const Town &town,
    const QVector<Driver> &drivers,
    const QVector<int> &assignedCount,
    const Order &order,
    double &selectedTime,
    double &selectedDistance,
    double &minimumScore)
{
    PathFinder pathFinder;

    int selectedDriver = -1;

    minimumScore = std::numeric_limits<double>::max();

    for (int i = 0; i < drivers.size(); i++)
    {
        const Driver &driver = drivers[i];

        if (assignedCount[i] >= driver.maxCapacity)
            continue;

        PathResult result =
            pathFinder.findShortestPath(
                town,
                town.warehouse.nodeId,
                order.deliveryNode,
                driver);

        if (!result.found)
            continue;

        double distance =
            calculateDistance(town, result.path);

        double runningCost =
            (distance / 100.0) *
            driver.runningCostPerKm;

        double score =
            result.totalTime + runningCost;

        if (score < minimumScore)
        {
            minimumScore = score;
            selectedDriver = i;

            selectedTime = result.totalTime;
            selectedDistance = distance;
        }
    }

    return selectedDriver;
}

// Assign orders
void Dispatcher::assignOrders(
    const Town &town,
    QVector<Driver> &drivers,
    QVector<Order> &orders)
{
    QVector<int> assignedCount(drivers.size(), 0);

    // Reset previous assignments
    for (Order &order : orders)
    {
        order.assignedDriverId = -1;
        order.status = OrderStatus::Pending;
    }

    // Reset driver status
    for (Driver &driver : drivers)
    {
        driver.status = DriverStatus::Available;
    }

    // -----------------------------------------
    // STEP 1: Reserve one order for each driver
    // -----------------------------------------

    int orderIndex = 0;

    for (int i = 0; i < drivers.size(); i++)
    {
        if (orderIndex >= orders.size())
            break;

        if (drivers[i].maxCapacity <= 0)
            continue;

        while (orderIndex < orders.size())
        {
            Order &order = orders[orderIndex];

            double selectedTime = 0.0;
            double selectedDistance = 0.0;
            double minimumScore = 0.0;

            // Check whether this driver can reach the order
            PathFinder pathFinder;

            PathResult result =
                pathFinder.findShortestPath(
                    town,
                    town.warehouse.nodeId,
                    order.deliveryNode,
                    drivers[i]);

            if (result.found)
            {
                double distance =
                    calculateDistance(town, result.path);

                double runningCost =
                    (distance / 100.0) *
                    drivers[i].runningCostPerKm;

                double score =
                    result.totalTime + runningCost;

                order.assignedDriverId = drivers[i].id;
                order.status = OrderStatus::Assigned;

                assignedCount[i]++;

                qDebug() << "Reserved Order:"
                         << order.orderId
                         << "for"
                         << drivers[i].name
                         << "Score:" << score;

                orderIndex++;
                break;
            }

            // This driver cannot reach this order.
            // Try the next order.
            orderIndex++;
        }
    }

    // -----------------------------------------
    // STEP 2: Optimize remaining orders
    // -----------------------------------------

    for (int i = orderIndex; i < orders.size(); i++)
    {
        Order &order = orders[i];

        double selectedTime = 0.0;
        double selectedDistance = 0.0;
        double minimumScore = 0.0;

        int selectedDriver =
            findBestDriver(
                town,
                drivers,
                assignedCount,
                order,
                selectedTime,
                selectedDistance,
                minimumScore);

        if (selectedDriver != -1)
        {
            order.assignedDriverId =
                drivers[selectedDriver].id;

            order.status = OrderStatus::Assigned;

            assignedCount[selectedDriver]++;

            qDebug() << "Order:"
                     << order.orderId
                     << "Assigned to:"
                     << drivers[selectedDriver].name
                     << "Travel Time:"
                     << selectedTime
                     << "Distance:"
                     << selectedDistance
                     << "Total Score:"
                     << minimumScore;
        }
        else
        {
            qDebug() << "Order:"
                     << order.orderId
                     << "Could not be assigned";
        }
    }

    // -----------------------------------------
    // STEP 3: Print assignment summary
    // -----------------------------------------

    qDebug() << "\n----- DRIVER ASSIGNMENT SUMMARY -----";

    for (int i = 0; i < drivers.size(); i++)
    {
        qDebug() << drivers[i].name
                 << "Assigned Orders:"
                 << assignedCount[i];
    }
}
