
#ifndef ROUTEPLANNER_H
#define ROUTEPLANNER_H

#include "town.h"
#include "driver.h"
#include "order.h"
#include "pathfinder.h"

struct DriverRoute
{
    int driverId;
    QVector<int> orderIds;
    QVector<int> routeNodes;

    double totalTime;
    double totalDistance;
    double totalRunningCost;
};

class RoutePlanner
{
public:
    QVector<DriverRoute> planRoutes(
        const Town &town,
        const QVector<Driver> &drivers,
        const QVector<Order> &orders
    ) const;
};

#endif
