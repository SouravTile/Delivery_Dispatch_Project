
#include "routeplanner.h"

#include <limits>
#include <QDebug>

QVector<DriverRoute> RoutePlanner::planRoutes(
    const Town &town,
    const QVector<Driver> &drivers,
    const QVector<Order> &orders) const
{
    QVector<DriverRoute> routes;

    PathFinder pathFinder;

    double totalTime = 0.0;
    double totalDistance = 0.0;
    double totalRunningCost = 0.0;

    for (const Driver &driver : drivers)
    {
        DriverRoute driverRoute;

        driverRoute.driverId = driver.id;
        driverRoute.totalTime = 0.0;
        driverRoute.totalDistance = 0.0;
        driverRoute.totalRunningCost = 0.0;

        int currentNode = town.warehouse.nodeId;

        driverRoute.routeNodes.append(currentNode);

        QVector<int> remainingOrders;

        // Collect orders assigned to this driver
        for (int i = 0; i < orders.size(); i++)
        {
            if (orders[i].assignedDriverId == driver.id &&
                orders[i].status == OrderStatus::Assigned)
            {
                remainingOrders.append(i);
            }
        }

        // Select the next delivery using time + running cost
        while (!remainingOrders.isEmpty())
        {
            int bestIndex = -1;

            PathResult bestPath;

            double minimumScore =
                std::numeric_limits<double>::max();

            for (int index : remainingOrders)
            {
                PathResult result =
                    pathFinder.findShortestPath(
                        town,
                        currentNode,
                        orders[index].deliveryNode,
                        driver
                    );

                if (!result.found)
                    continue;

                double distance = 0.0;

                // Calculate path distance
                for (int j = 0; j < result.path.size() - 1; j++)
                {
                    int from = result.path[j];
                    int to = result.path[j + 1];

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

                double runningCost =
                    (distance / 100.0) *
                    driver.runningCostPerKm;

                double score =
                    result.totalTime + runningCost;

                if (score < minimumScore)
                {
                    minimumScore = score;
                    bestIndex = index;
                    bestPath = result;
                }
            }

            if (bestIndex == -1)
                break;

            // Append selected route
            for (int i = 1; i < bestPath.path.size(); i++)
            {
                driverRoute.routeNodes.append(
                    bestPath.path[i]);
            }

            driverRoute.totalTime += bestPath.totalTime;

            // Calculate selected path distance
            double distance = 0.0;

            for (int j = 0; j < bestPath.path.size() - 1; j++)
            {
                int from = bestPath.path[j];
                int to = bestPath.path[j + 1];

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

            driverRoute.totalDistance += distance;

            driverRoute.totalRunningCost +=
                (distance / 100.0) *
                driver.runningCostPerKm;

            driverRoute.orderIds.append(
                orders[bestIndex].orderId);

            currentNode =
                orders[bestIndex].deliveryNode;

            remainingOrders.removeOne(bestIndex);
        }

        // Driver optimization report
        qDebug() << "\n===== DRIVER OPTIMIZATION REPORT =====";

        qDebug() << "Driver ID:"
                 << driverRoute.driverId;

        qDebug() << "Orders:"
                 << driverRoute.orderIds;

        qDebug() << "Total Travel Time:"
                 << driverRoute.totalTime;

        qDebug() << "Total Distance:"
                 << driverRoute.totalDistance;

        qDebug() << "Running Cost:"
                 << driverRoute.totalRunningCost;

        qDebug() << "======================================";

        // Accumulate overall statistics
        totalTime += driverRoute.totalTime;
        totalDistance += driverRoute.totalDistance;
        totalRunningCost += driverRoute.totalRunningCost;

        routes.append(driverRoute);
    }

    // Overall optimization report
    qDebug() << "\n========== OVERALL OPTIMIZATION ==========";

    qDebug() << "Total Drivers:" << drivers.size();
    qDebug() << "Total Orders:" << orders.size();
    qDebug() << "Total Travel Time:" << totalTime;
    qDebug() << "Total Distance:" << totalDistance;
    qDebug() << "Total Running Cost:" << totalRunningCost;

    qDebug() << "==========================================";

    return routes;
}
