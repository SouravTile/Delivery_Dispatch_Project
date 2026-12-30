
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

#include "rolemanager.h"
#include "networkserver.h"
#include "databasemanager.h"

class QLabel;
class QPushButton;
class QComboBox;
class QStackedWidget;
class QWidget;
class DispatchMapWidget;
class AnalyticsWidget;
class QTableWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);


private slots:
    void generateNewTown();
    void changeRole(int index);
    void updateDriverView(int index);
    void updateCustomerView(int index);

private:
    void updateOptimizationSummary();
    void createInstructorView();
    void createDriverView();
    void createCustomerView();
    void updateAnalytics();
    void updateDeliveryHistory();

    NetworkServer *networkServer;
    DatabaseManager *databaseManager;

    QComboBox *roleComboBox;
    QStackedWidget *viewStack;

    QWidget *instructorPage;
    QWidget *driverPage;
    QWidget *customerPage;

    DispatchMapWidget *mapWidget;
    AnalyticsWidget *analyticsWidget;
    QPushButton *generateButton;

    QComboBox *driverComboBox;
    QComboBox *customerComboBox;

    QLabel *orderLabel;
    QLabel *driverLabel;
    QLabel *warehouseLabel;

    QLabel *assignedOrdersLabel;
    QLabel *totalTimeLabel;
    QLabel *totalDistanceLabel;
    QLabel *totalCostLabel;

    QLabel *driverDetailsLabel;
    QLabel *customerDetailsLabel;

    QTableWidget *historyTable;
    QComboBox *historyFilter;
};

#endif
