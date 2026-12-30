
#include "databasemanager.h"

#include <QSqlError>
#include <QSqlQuery>
#include <QDebug>
#include <QMessageBox>
#include <QFileDialog>

// Constructor
DatabaseManager::DatabaseManager(QObject *parent)
    : QObject(parent)
{
}

// Connect SQLite Database
bool DatabaseManager::connectDatabase()
{
    if (QSqlDatabase::contains("DeliveryConnection"))
    {
        database = QSqlDatabase::database("DeliveryConnection");
    }
    else
    {
        database = QSqlDatabase::addDatabase(
            "QSQLITE", "DeliveryConnection");
    }

    database.setDatabaseName("delivery_dispatch.db");

    if (!database.open())
    {
        qDebug() << "Database Connection Failed:"
                 << database.lastError().text();

        return false;
    }

    qDebug() << "Database Connected Successfully!";

    return true;
}

// Create Database Tables
bool DatabaseManager::createTables()
{
    if (!database.isOpen())
        return false;

    QSqlQuery query(database);

    QString driversTable =
        "CREATE TABLE IF NOT EXISTS drivers ("
        "id INTEGER PRIMARY KEY, "
        "name TEXT NOT NULL, "
        "vehicle TEXT, "
        "status TEXT)";

    if (!query.exec(driversTable))
    {
        qDebug() << "Drivers Table Error:"
                 << query.lastError().text();
        return false;
    }

    QString customersTable =
        "CREATE TABLE IF NOT EXISTS customers ("
        "id INTEGER PRIMARY KEY, "
        "name TEXT NOT NULL)";

    if (!query.exec(customersTable))
    {
        qDebug() << "Customers Table Error:"
                 << query.lastError().text();
        return false;
    }

    QString ordersTable =
        "CREATE TABLE IF NOT EXISTS orders ("
        "id INTEGER PRIMARY KEY, "
        "customer_id INTEGER, "
        "delivery_node INTEGER, "
        "assigned_driver_id INTEGER, "
        "status TEXT)";

    if (!query.exec(ordersTable))
    {
        qDebug() << "Orders Table Error:"
                 << query.lastError().text();
        return false;
    }

    qDebug() << "Database Tables Created Successfully!";

    return true;
}

// Insert Driver
bool DatabaseManager::insertDriver(
    int id,
    const QString &name,
    const QString &vehicle,
    const QString &status)
{
    if (!database.isOpen())
        return false;

    QSqlQuery query(database);

    query.prepare(
        "INSERT OR REPLACE INTO drivers "
        "(id, name, vehicle, status) "
        "VALUES (:id, :name, :vehicle, :status)"
    );

    query.bindValue(":id", id);
    query.bindValue(":name", name);
    query.bindValue(":vehicle", vehicle);
    query.bindValue(":status", status);

    if (!query.exec())
    {
        qDebug() << "Driver Insert Error:"
                 << query.lastError().text();

        return false;
    }

    qDebug() << "Driver Saved:" << name;

    return true;
}

// Insert Order
bool DatabaseManager::insertOrder(
    int id,
    int customerId,
    int deliveryNode,
    int assignedDriverId,
    const QString &status)
{
    if (!database.isOpen())
        return false;

    QSqlQuery query(database);

    query.prepare(
        "INSERT OR REPLACE INTO orders "
        "(id, customer_id, delivery_node, assigned_driver_id, status) "
        "VALUES (:id, :customerId, :deliveryNode, :driverId, :status)"
    );

    query.bindValue(":id", id);
    query.bindValue(":customerId", customerId);
    query.bindValue(":deliveryNode", deliveryNode);
    query.bindValue(":driverId", assignedDriverId);
    query.bindValue(":status", status);

    if (!query.exec())
    {
        qDebug() << "Order Insert Error:"
                 << query.lastError().text();

        return false;
    }

    qDebug() << "Order Saved:" << id;

    return true;
}

// Display Drivers
void DatabaseManager::displayDrivers()
{
    if (!database.isOpen())
        return;

    QSqlQuery query(database);

    if (!query.exec("SELECT * FROM drivers"))
    {
        qDebug() << "Driver Retrieval Error:"
                 << query.lastError().text();

        return;
    }

    qDebug() << "----- SAVED DRIVERS -----";

    while (query.next())
    {
        qDebug() << "ID:" << query.value("id").toInt()
                 << "Name:" << query.value("name").toString()
                 << "Vehicle:" << query.value("vehicle").toString()
                 << "Status:" << query.value("status").toString();
    }
}

// Close Database
void DatabaseManager::closeDatabase()
{
    if (database.isOpen())
    {
        database.close();
        qDebug() << "Database Connection Closed!";
    }
}

// Check Database Connection
bool DatabaseManager::isConnected() const
{
    return database.isOpen();
}

void DatabaseManager::displayOrders()
{
    if (!database.isOpen())
        return;

    QSqlQuery query(database);

    if (!query.exec("SELECT * FROM orders"))
    {
        qDebug() << "Order Retrieval Error:"
                 << query.lastError().text();

        return;
    }

    qDebug() << "----- SAVED ORDERS -----";

    while (query.next())
    {
        qDebug() << "Order ID:"
                 << query.value("id").toInt()
                 << "Customer ID:"
                 << query.value("customer_id").toInt()
                 << "Delivery Node:"
                 << query.value("delivery_node").toInt()
                 << "Driver ID:"
                 << query.value("assigned_driver_id").toInt()
                 << "Status:"
                 << query.value("status").toString();
    }
}
bool DatabaseManager::clearSimulationData()
{
    if (!database.isOpen())
        return false;

    QSqlQuery query(database);

    if (!query.exec("DELETE FROM orders"))
    {
        qDebug() << "Failed to clear orders:"
                 << query.lastError().text();
        return false;
    }

    if (!query.exec("DELETE FROM drivers"))
    {
        qDebug() << "Failed to clear drivers:"
                 << query.lastError().text();
        return false;
    }

    qDebug() << "Previous simulation data cleared!";
    return true;
}
QString DatabaseManager::generateDatabaseReport()
{
    if (!database.isOpen())
        return "Database is not connected.";

    QString report;

    QSqlQuery summary(database);

    if (!summary.exec(
        "SELECT COUNT(*), "
        "SUM(CASE WHEN status = 'Delivered' THEN 1 ELSE 0 END), "
        "SUM(CASE WHEN status = 'Assigned' THEN 1 ELSE 0 END), "
        "SUM(CASE WHEN status = 'Pending' THEN 1 ELSE 0 END) "
        "FROM orders"))
    {
        return "Failed to generate order report: "
               + summary.lastError().text();
    }

    if (summary.next())
    {
        report += "========== ORDER SUMMARY ==========\n\n";

        report += QString("Total Orders: %1\n")
                      .arg(summary.value(0).toInt());

        report += QString("Delivered Orders: %1\n")
                      .arg(summary.value(1).toInt());

        report += QString("Assigned Orders: %1\n")
                      .arg(summary.value(2).toInt());

        report += QString("Pending Orders: %1\n\n")
                      .arg(summary.value(3).toInt());
    }

    report += "========== DRIVER PERFORMANCE ==========\n\n";

    QSqlQuery drivers(database);

    if (!drivers.exec(
        "SELECT d.id, d.name, d.vehicle, "
        "COUNT(o.id), "
        "SUM(CASE WHEN o.status = 'Delivered' THEN 1 ELSE 0 END) "
        "FROM drivers d "
        "LEFT JOIN orders o "
        "ON d.id = o.assigned_driver_id "
        "GROUP BY d.id, d.name, d.vehicle "
        "ORDER BY d.id"))
    {
        return "Failed to generate driver report: "
               + drivers.lastError().text();
    }

    while (drivers.next())
    {
        report += QString("Driver ID: %1\n")
                      .arg(drivers.value(0).toInt());

        report += QString("Name: %1\n")
                      .arg(drivers.value(1).toString());

        report += QString("Vehicle: %1\n")
                      .arg(drivers.value(2).toString());

        report += QString("Assigned Orders: %1\n")
                      .arg(drivers.value(3).toInt());

        report += QString("Delivered Orders: %1\n\n")
                      .arg(drivers.value(4).toInt());
    }

    report += "========================================";

    return report;
}
QString DatabaseManager::getDatabaseReport() const
{
    if (!database.isOpen())
        return "Database is not connected.";

    QString report;

    QSqlQuery query(database);

    // Order statistics
    if (query.exec(
            "SELECT COUNT(*), "
            "SUM(CASE WHEN status = 'Delivered' THEN 1 ELSE 0 END), "
            "SUM(CASE WHEN status = 'Assigned' THEN 1 ELSE 0 END), "
            "SUM(CASE WHEN status = 'Pending' THEN 1 ELSE 0 END) "
            "FROM orders"))
    {
        if (query.next())
        {
            report += "========== ORDER SUMMARY ==========\n\n";
            report += QString("Total Orders: %1\n").arg(query.value(0).toInt());
            report += QString("Delivered: %1\n").arg(query.value(1).toInt());
            report += QString("Assigned: %1\n").arg(query.value(2).toInt());
            report += QString("Pending: %1\n\n").arg(query.value(3).toInt());
        }
    }
    else
    {
        return "Failed to retrieve order statistics:\n"
               + query.lastError().text();
    }

    // Driver-wise statistics
    report += "========== DRIVER STATISTICS ==========\n\n";

    if (query.exec(
            "SELECT d.name, "
            "COUNT(o.id), "
            "SUM(CASE WHEN o.status = 'Delivered' THEN 1 ELSE 0 END) "
            "FROM drivers d "
            "LEFT JOIN orders o ON d.id = o.assigned_driver_id "
            "GROUP BY d.id, d.name "
            "ORDER BY d.id"))
    {
        while (query.next())
        {
            report += QString("Driver: %1\n").arg(query.value(0).toString());
            report += QString("Assigned Orders: %1\n").arg(query.value(1).toInt());
            report += QString("Delivered Orders: %1\n\n").arg(query.value(2).toInt());
        }
    }

    // Order history
    report += "========== ORDER HISTORY ==========\n\n";

    if (query.exec(
            "SELECT id, customer_id, delivery_node, "
            "assigned_driver_id, status "
            "FROM orders ORDER BY id"))
    {
        while (query.next())
        {
            report += QString(
                "Order: %1 | Customer: %2 | Node: %3 | Driver: %4 | Status: %5\n")
                .arg(query.value(0).toInt())
                .arg(query.value(1).toInt())
                .arg(query.value(2).toInt())
                .arg(query.value(3).toInt())
                .arg(query.value(4).toString());
        }
    }

    return report;
}
bool DatabaseManager::exportOrdersToCSV(
    const QString &filePath) const
{
    if (!database.isOpen())
        return false;

    QFile file(filePath);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    QTextStream out(&file);

    out << "Order ID,Customer ID,Delivery Node,"
           "Driver ID,Status\n";

    QSqlQuery query(database);

    if (!query.exec(
            "SELECT id, customer_id, delivery_node, "
            "assigned_driver_id, status "
            "FROM orders ORDER BY id"))
    {
        file.close();
        return false;
    }

    while (query.next())
    {
        out << query.value(0).toString() << ","
            << query.value(1).toString() << ","
            << query.value(2).toString() << ","
            << query.value(3).toString() << ","
            << query.value(4).toString() << "\n";
    }

    file.close();

    return true;
}
QString DatabaseManager::getDeliveryPerformanceReport() const
{
    if (!database.isOpen())
        return "Database is not connected.";

    QString report;
    QSqlQuery query(database);

    // Overall delivery performance
    if (!query.exec(
            "SELECT COUNT(*), "
            "SUM(CASE WHEN status = 'Delivered' THEN 1 ELSE 0 END) "
            "FROM orders"))
    {
        return "Unable to retrieve delivery statistics.";
    }

    int totalOrders = 0;
    int deliveredOrders = 0;

    if (query.next())
    {
        totalOrders = query.value(0).toInt();
        deliveredOrders = query.value(1).toInt();
    }

    int openOrders = totalOrders - deliveredOrders;

    double completionRate = 0.0;
    double pendingRate = 0.0;

    if (totalOrders > 0)
    {
        completionRate =
            (deliveredOrders * 100.0) / totalOrders;

        pendingRate =
            (openOrders * 100.0) / totalOrders;
    }

    report += "========== DELIVERY PERFORMANCE ==========\n\n";

    report += QString("Total Orders: %1\n").arg(totalOrders);
    report += QString("Completed Deliveries: %1\n").arg(deliveredOrders);
    report += QString("Open Deliveries: %1\n").arg(openOrders);

    report += QString("Completion Rate: %1%\n")
                  .arg(completionRate, 0, 'f', 2);

    report += QString("Open Delivery Rate: %1%\n\n")
                  .arg(pendingRate, 0, 'f', 2);

    // Driver-wise delivery performance
    report += "========== DRIVER PERFORMANCE ==========\n\n";

    if (query.exec(
            "SELECT d.name, "
            "COUNT(o.id), "
            "SUM(CASE WHEN o.status = 'Delivered' THEN 1 ELSE 0 END) "
            "FROM drivers d "
            "LEFT JOIN orders o ON d.id = o.assigned_driver_id "
            "GROUP BY d.id, d.name "
            "ORDER BY d.id"))
    {
        while (query.next())
        {
            QString driverName = query.value(0).toString();
            int assigned = query.value(1).toInt();
            int completed = query.value(2).toInt();

            double efficiency = 0.0;

            if (assigned > 0)
            {
                efficiency =
                    (completed * 100.0) / assigned;
            }

            report += QString("Driver: %1\n").arg(driverName);

            report += QString("Assigned Orders: %1\n")
                          .arg(assigned);

            report += QString("Completed Orders: %1\n")
                          .arg(completed);

            report += QString("Delivery Efficiency: %1%\n\n")
                          .arg(efficiency, 0, 'f', 2);
        }
    }

    return report;
}
