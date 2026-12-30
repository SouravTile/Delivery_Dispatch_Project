
#ifndef DATABASEMANAGER_H
#define DATABASEMANAGER_H

#include <QObject>
#include <QSqlDatabase>
#include <QString>

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);

    bool connectDatabase();

    bool createTables();

    void closeDatabase();

    bool isConnected() const;

    // Insert driver into database
    bool insertDriver(
        int id,
        const QString &name,
        const QString &vehicle,
        const QString &status
    );
    void displayOrders();

    // Retrieve driver from database
    void displayDrivers();
    // Insert order into database
    bool insertOrder(
        int id,
        int customerId,
        int deliveryNode,
        int assignedDriverId,
        const QString &status
    );
    bool clearSimulationData();
    QString generateDatabaseReport();
    QString getDatabaseReport() const;
    bool exportOrdersToCSV(const QString &filePath) const;
    QString getDeliveryPerformanceReport() const;

private:
    QSqlDatabase database;
};

#endif
