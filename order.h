#ifndef ORDER_H
#define ORDER_H

#include "town.h"
#include <QVector>

enum class OrderStatus
{
    Pending,
    Assigned,
    Delivered
};

struct Order
{
    int orderId;
    int customerId;
    int houseId;
    int deliveryNode;

    int assignedDriverId;

    OrderStatus status;
};

QVector<Order> createOrders(const Town &town);

#endif
