
#include "dispatchmapwidget.h"
#include "towngenerator.h"
#include "driver.h"
#include "order.h"
#include "dispatcher.h"
#include "routeplanner.h"


#include <QPainter>
#include <QDebug>
#include <QPen>
#include <QFont>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonDocument>

// Constructor

DispatchMapWidget::DispatchMapWidget(QWidget *parent)
    : QWidget(parent),
      networkUpdateCounter(0)
{
    setMinimumSize(650, 400);

    connect(&simulationEngine,
            &SimulationEngine::simulationUpdated,
            this,
            [this]()
    {
        update();

        publishDashboardStats();
        publishDriverInfo();

        networkUpdateCounter++;

        if (networkUpdateCounter >= 4)
        {
            networkUpdateCounter = 0;
            publishNetworkUpdate();
        }
    });
}



// Generate Town
void DispatchMapWidget::generateTown()
{
    TownGenerator generator;
    town = generator.generateTown();
    networkUpdateCounter = 0;

    // Step 1: Create drivers
    QVector<Driver> drivers =
        createDrivers(town.warehouse.nodeId);

    // Step 2: Create orders
    QVector<Order> orders = createOrders(town);

    // Step 3: Assign orders
    Dispatcher dispatcher;

    dispatcher.assignOrders(
        town,
        drivers,
        orders
    );

    // Step 4: Print assignment summary
    qDebug() << "\n========== ASSIGNMENT SUMMARY ==========";

    for (const Order &order : orders)
    {
        qDebug() << "Order:" << order.orderId
                 << "Driver ID:" << order.assignedDriverId
                 << "Status:"
                 << (order.status == OrderStatus::Assigned
                     ? "Assigned" : "Pending");
    }

    // Step 5: Plan driver routes
    RoutePlanner planner;

    plannedRoutes =
        planner.planRoutes(town, drivers, orders);

    // Step 6: Print route summary
    qDebug() << "\n========== DRIVER ROUTES ==========";

    for (const DriverRoute &route : plannedRoutes)
    {
        qDebug() << "\nDriver ID:" << route.driverId;
        qDebug() << "Assigned Orders:" << route.orderIds;

        QString routeText;

        for (int node : route.routeNodes)
        {
            routeText += QString::number(node) + " -> ";
        }

        qDebug() << "Route:" << routeText;
        qDebug() << "Total Travel Time:" << route.totalTime;
    }

    qDebug() << "\n========== END ROUTES ==========";

    // Step 7: Start simulation
    simulationEngine.startSimulation(
        town,
        drivers,
        orders,
        plannedRoutes
    );

    publishDashboardStats();
    publishDriverInfo();
    // Send initial data to TCP server
    publishNetworkUpdate();
    update();
}


// Get House Count
int DispatchMapWidget::getHouseCount() const
{
    return town.houses.size();
}


// Paint Event
void DispatchMapWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter p(this);

    p.setRenderHint(QPainter::Antialiasing);
    p.save();

    // Scale drawing
    p.scale(width() / 900.0,
            height() / 500.0);

    // Background
    p.fillRect(
        QRectF(0, 0, 900, 500),
        QColor("#EAF0E6")
    );

    // Draw roads
    for (const RoadEdge &road : town.roads)
    {
        QPointF start =
            town.nodes[road.fromNode].position;

        QPointF end =
            town.nodes[road.toNode].position;

        if (road.type == RoadType::Highway)
        {
            p.setPen(QPen(
                QColor("#F5C542"),
                25,
                Qt::SolidLine,
                Qt::RoundCap
            ));
        }
        else
        {
            p.setPen(QPen(
                QColor("#C6CBD2"),
                18,
                Qt::SolidLine,
                Qt::RoundCap
            ));
        }

        p.drawLine(start, end);
    }

    // Draw buildings
    p.setPen(Qt::NoPen);
    p.setBrush(QColor("#9DB3C4"));

    for (const Building &building : town.buildings)
    {
        p.drawRoundedRect(
            building.rect,
            3,
            3
        );
    }

    // Draw planned driver routes
    for (const DriverRoute &route : plannedRoutes)
    {
        QColor routeColor;

        if (route.driverId == 1)
            routeColor = QColor("#16A34A");
        else if (route.driverId == 2)
            routeColor = QColor("#2563EB");
        else
            routeColor = QColor("#DC2626");

        p.setPen(QPen(
            routeColor,
            4,
            Qt::DashLine,
            Qt::RoundCap,
            Qt::RoundJoin
        ));

        for (int i = 0;
             i < route.routeNodes.size() - 1;
             i++)
        {
            QPointF start =
                town.nodes[route.routeNodes[i]].position;

            QPointF end =
                town.nodes[route.routeNodes[i + 1]].position;

            p.drawLine(start, end);
        }
    }

    // Draw warehouse
    QRectF warehouse(
        town.warehouse.position.x() - 28,
        town.warehouse.position.y() - 22,
        56,
        44
    );

    p.setBrush(QColor("#172554"));
    p.setPen(Qt::NoPen);

    p.drawRoundedRect(
        warehouse,
        5,
        5
    );

    p.setPen(Qt::white);
    p.setFont(QFont(
        "Arial",
        12,
        QFont::Bold
    ));

    p.drawText(
        warehouse,
        Qt::AlignCenter,
        "W"
    );

    // Draw delivery houses
    p.setBrush(QColor("#FFF1D6"));

    p.setPen(QPen(
        QColor("#B45309"),
        2
    ));

    p.setFont(QFont(
        "Arial",
        10,
        QFont::Bold
    ));

    for (const DeliveryHouse &house : town.houses)
    {
        QRectF marker(
            house.position.x() - 15,
            house.position.y() - 13,
            30,
            26
        );

        p.drawRect(marker);

        p.setPen(QColor("#78350F"));

        p.drawText(
            marker,
            Qt::AlignCenter,
            QString::number(house.id)
        );

        p.setPen(QPen(
            QColor("#B45309"),
            2
        ));
    }

    // Draw moving drivers
    for (const Driver &driver :
         simulationEngine.getDrivers())
    {
        QColor driverColor;

        if (driver.vehicleType == VehicleType::Walking)
            driverColor = QColor("#16A34A");
        else if (driver.vehicleType == VehicleType::TwoWheeler)
            driverColor = QColor("#2563EB");
        else
            driverColor = QColor("#DC2626");

        p.setPen(QPen(Qt::white, 2));
        p.setBrush(driverColor);

        p.drawEllipse(
            driver.position,
            9,
            9
        );
    }

    p.restore();
}


// Publish Dashboard Statistics
void DispatchMapWidget::publishDashboardStats()
{
    const QVector<Order> &orders =
        simulationEngine.getOrders();

    const QVector<Driver> &drivers =
        simulationEngine.getDrivers();

    int pendingOrders = 0;
    int deliveredOrders = 0;
    int activeDrivers = 0;

    for (const Order &order : orders)
    {
        if (order.status == OrderStatus::Delivered)
            deliveredOrders++;
        else
            pendingOrders++;
    }

    for (const Driver &driver : drivers)
    {
        if (driver.status == DriverStatus::Delivering)
            activeDrivers++;
    }

    emit dashboardUpdated(
        orders.size(),
        pendingOrders,
        deliveredOrders,
        activeDrivers
    );
}


// Publish Driver Information
void DispatchMapWidget::publishDriverInfo()
{
    const QVector<Driver> &drivers =
        simulationEngine.getDrivers();

    const QVector<Order> &orders =
        simulationEngine.getOrders();

    QString details;

    for (const Driver &driver : drivers)
    {
        QString vehicle;
        QString status;

        switch (driver.vehicleType)
        {
        case VehicleType::Walking:
            vehicle = "Walking";
            break;

        case VehicleType::TwoWheeler:
            vehicle = "2-Wheeler";
            break;

        case VehicleType::Truck:
            vehicle = "Truck";
            break;
        }

        switch (driver.status)
        {
        case DriverStatus::Available:
            status = "Available";
            break;

        case DriverStatus::Delivering:
            status = "Delivering";
            break;

        case DriverStatus::Completed:
            status = "Completed";
            break;
        }

        int assigned = 0;
        int delivered = 0;

        for (const Order &order : orders)
        {
            if (order.assignedDriverId == driver.id)
            {
                assigned++;

                if (order.status == OrderStatus::Delivered)
                    delivered++;
            }
        }

        details += QString(
            "Driver: %1\n"
            "Vehicle: %2\n"
            "Status: %3\n"
            "Location: (%4, %5)\n"
            "Assigned Orders: %6\n"
            "Delivered Orders: %7\n"
            "-----------------------------\n"
        )
        .arg(driver.name)
        .arg(vehicle)
        .arg(status)
        .arg(driver.position.x(), 0, 'f', 1)
        .arg(driver.position.y(), 0, 'f', 1)
        .arg(assigned)
        .arg(delivered);
    }

    emit driverInfoUpdated(details);
}

void DispatchMapWidget::publishNetworkUpdate()
{
    QJsonObject root;

    QJsonArray driversArray;

    const QVector<Driver> &drivers =
        simulationEngine.getDrivers();

    for (const Driver &driver : drivers)
    {
        QJsonObject driverObject;

        driverObject["id"] = driver.id;
        driverObject["name"] = driver.name;
        driverObject["x"] = driver.position.x();
        driverObject["y"] = driver.position.y();
        driverObject["currentNode"] = driver.currentNode;

        QString vehicle;

        switch (driver.vehicleType)
        {
        case VehicleType::Walking:
            vehicle = "Walking";
            break;

        case VehicleType::TwoWheeler:
            vehicle = "Two Wheeler";
            break;

        case VehicleType::Truck:
            vehicle = "Truck";
            break;
        }

        driverObject["vehicle"] = vehicle;

        QString status;

        switch (driver.status)
        {
        case DriverStatus::Available:
            status = "Available";
            break;

        case DriverStatus::Delivering:
            status = "Delivering";
            break;

        case DriverStatus::Completed:
            status = "Completed";
            break;
        }

        driverObject["status"] = status;

        driversArray.append(driverObject);
    }

    QJsonArray ordersArray;

    const QVector<Order> &orders =
        simulationEngine.getOrders();

    for (const Order &order : orders)
    {
        QJsonObject orderObject;

        orderObject["orderId"] = order.orderId;
        orderObject["customerId"] = order.customerId;
        orderObject["deliveryNode"] = order.deliveryNode;
        orderObject["assignedDriverId"] =
            order.assignedDriverId;

        QString status;

        switch (order.status)
        {
        case OrderStatus::Pending:
            status = "Pending";
            break;

        case OrderStatus::Assigned:
            status = "Assigned";
            break;

        case OrderStatus::Delivered:
            status = "Delivered";
            break;
        }

        orderObject["status"] = status;

        ordersArray.append(orderObject);
    }

    root["drivers"] = driversArray;
    root["orders"] = ordersArray;

    QJsonDocument document(root);

    QString jsonMessage =
        QString::fromUtf8(
            document.toJson(QJsonDocument::Compact));

    emit networkUpdateReady(jsonMessage);
}
