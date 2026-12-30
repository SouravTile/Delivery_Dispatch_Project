#include "order.h"

QVector<Order> createOrders(const Town &town)
{
    QVector<Order> orders;

    for (int i = 0; i < town.houses.size(); i++)
    {
        const DeliveryHouse &house = town.houses[i];

        Order order;

        order.orderId = i + 1;
        order.customerId = i + 1;
        order.houseId = house.id;
        order.deliveryNode = house.nodeId;

        order.assignedDriverId = -1;
        order.status = OrderStatus::Pending;

        orders.append(order);
    }

    return orders;
}
