#ifndef DISPATCHER_H
#define DISPATCHER_H

#include "town.h"
#include "driver.h"
#include "order.h"
#include "pathfinder.h"

class Dispatcher
{
public:
    void assignOrders(
        const Town &town,
        QVector<Driver> &drivers,
        QVector<Order> &orders
    );
};

#endif
