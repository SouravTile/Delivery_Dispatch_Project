
#ifndef DISPATCHMAPWIDGET_H
#define DISPATCHMAPWIDGET_H

#include <QWidget>

#include "town.h"
#include "simulationengine.h"
#include "routeplanner.h"

class QPaintEvent;

class DispatchMapWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DispatchMapWidget(QWidget *parent = nullptr);

    void generateTown();

    int getHouseCount() const;

    QVector<DriverRoute> getPlannedRoutes() const
    {
        return plannedRoutes;
    }

    // Access simulation data
    const QVector<Driver>& getDrivers() const
    {
        return simulationEngine.getDrivers();
    }

    const QVector<Order>& getOrders() const
    {
        return simulationEngine.getOrders();
    }

protected:
    void paintEvent(QPaintEvent *event) override;

signals:
    void dashboardUpdated(
        int totalOrders,
        int pendingOrders,
        int deliveredOrders,
        int activeDrivers
    );

    void driverInfoUpdated(const QString &details);
    void networkUpdateReady(const QString &jsonMessage);

private:
    Town town;
    SimulationEngine simulationEngine;

    void publishDashboardStats();
    void publishDriverInfo();
    void publishNetworkUpdate();
    int networkUpdateCounter;

    QVector<DriverRoute> plannedRoutes;

};

#endif
