#include "mainwindow.h"
#include "dispatchmapwidget.h"
#include "routeplanner.h"
#include "rolemanager.h"
#include "networkserver.h"

#include <QComboBox>
#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QFrame>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QGridLayout>
#include <QStringList>
#include <QDockWidget>
#include <QStackedWidget>
#include <QDebug>
#include <QDialog>
#include <QTextEdit>
#include <QMessageBox>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include "analyticswidget.h"
#include <QTableWidget>
#include <QHeaderView>
#include <QTableWidgetItem>
#include <QScrollArea>

// --------------------------------------------------
// Helper functions
// --------------------------------------------------

static QString getVehicleName(VehicleType type)
{
    switch (type)
    {
    case VehicleType::Walking:
        return "Walking";

    case VehicleType::TwoWheeler:
        return "2-Wheeler";

    case VehicleType::Truck:
        return "Truck";
    }

    return "Unknown";
}

static QString getDriverStatus(DriverStatus status)
{
    switch (status)
    {
    case DriverStatus::Available:
        return "Available";

    case DriverStatus::Delivering:
        return "Delivering";

    case DriverStatus::Completed:
        return "Completed";
    }

    return "Unknown";
}

static QString getOrderStatus(OrderStatus status)
{
    switch (status)
    {
    case OrderStatus::Pending:
        return "Pending";

    case OrderStatus::Assigned:
        return "Assigned";

    case OrderStatus::Delivered:
        return "Delivered";
    }

    return "Unknown";
}




static void saveSimulationToDatabase(
    DatabaseManager *db,
    DispatchMapWidget *map,
    bool forceSave = false)
{
    if (!db || !db->isConnected() || !map)
        return;

    static QString lastSnapshot;

    const QVector<Driver> &drivers = map->getDrivers();
    const QVector<Order> &orders = map->getOrders();

    QString snapshot;

    // Track driver changes
    for (const Driver &driver : drivers)
    {
        snapshot += QString("D:%1:%2:%3:%4|")
            .arg(driver.id)
            .arg(driver.name)
            .arg(getVehicleName(driver.vehicleType))
            .arg(getDriverStatus(driver.status));
    }

    // Track order changes
    for (const Order &order : orders)
    {
        snapshot += QString("O:%1:%2:%3:%4:%5|")
            .arg(order.orderId)
            .arg(order.customerId)
            .arg(order.deliveryNode)
            .arg(order.assignedDriverId)
            .arg(getOrderStatus(order.status));
    }

    // Skip database writes if nothing changed
    if (!forceSave && snapshot == lastSnapshot)
        return;

    bool saveSucceeded = true;

    // Save drivers
    for (const Driver &driver : drivers)
    {
        if (!db->insertDriver(
                driver.id,
                driver.name,
                getVehicleName(driver.vehicleType),
                getDriverStatus(driver.status)))
        {
            qDebug() << "Failed to save driver:" << driver.id;
            saveSucceeded = false;
        }
    }

    // Save orders
    for (const Order &order : orders)
    {
        if (!db->insertOrder(
                order.orderId,
                order.customerId,
                order.deliveryNode,
                order.assignedDriverId,
                getOrderStatus(order.status)))
        {
            qDebug() << "Failed to save order:" << order.orderId;
            saveSucceeded = false;
        }
    }

    // Update snapshot only after every write succeeds
    if (saveSucceeded)
    {
        lastSnapshot = snapshot;

        qDebug() << "Simulation Changes Saved to SQLite!";
        db->displayOrders();
    }
    else
    {
        qDebug() << "Database save incomplete. Will retry.";
    }
}





// --------------------------------------------------
// Constructor
// --------------------------------------------------

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle("Delivery Dispatch Management System");
    resize(1250, 800);
    // --------------------------------------------------
    // SQLITE DATABASE
    // --------------------------------------------------

    databaseManager = new DatabaseManager(this);

    if (databaseManager->connectDatabase())
    {
        if (databaseManager->createTables())
        {
            qDebug() << "Delivery Dispatch Database Ready!";
            databaseManager->clearSimulationData();
        }
        else
        {
            qDebug() << "Database Table Creation Failed!";
        }
    }
    else
    {
        qDebug() << "Database Initialization Failed!";
    }



    // Display saved drivers

    databaseManager->displayDrivers();
    databaseManager->displayOrders();

    // --------------------------------------------------
    // TCP SERVER
    // --------------------------------------------------

    networkServer = new NetworkServer(this);

    if (networkServer->startServer(45454))
    {
        qDebug() << "Delivery Dispatch TCP Server is running";
    }

    connect(networkServer,
            &NetworkServer::clientConnected,
            this,
            []()
    {
        qDebug() << "A client connected";
    });

    connect(networkServer,
            &NetworkServer::clientDisconnected,
            this,
            []()
    {
        qDebug() << "A client disconnected";
    });

    connect(networkServer,
            &NetworkServer::messageReceived,
            this,
            [](const QString &message)
    {
        qDebug() << "Client Message:" << message;
    });



    // Central widget
    QWidget *central = new QWidget(this);
    setCentralWidget(central);

    QHBoxLayout *rootLayout = new QHBoxLayout(central);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // --------------------------------------------------
    // SIDEBAR
    // --------------------------------------------------

    QWidget *sidebar = new QWidget;
    sidebar->setFixedWidth(210);
    sidebar->setStyleSheet("background-color: #172554;");

    QVBoxLayout *sideLayout = new QVBoxLayout(sidebar);

    QLabel *logo = new QLabel("DELIVERY\nDISPATCH");

    logo->setStyleSheet(
        "color: white;"
        "font-size: 22px;"
        "font-weight: bold;"
        "padding: 20px;");

    sideLayout->addWidget(logo);

    QStringList menuItems;

    menuItems << "Dashboard"
              << "Manage Orders"
              << "Delivery Agents"
              << "Dispatch Orders"
              << "Track Deliveries"
              << "Reports";

    for (const QString &item : menuItems)
    {
        QPushButton *button = new QPushButton(item);
        button->setMinimumHeight(45);

        button->setStyleSheet(
            "QPushButton {"
            "background-color: #2c3e50;"
            "color: white;"
            "border: none;"
            "padding: 10px;"
            "text-align: left;"
            "}"
            "QPushButton:hover {"
            "background-color: #34495e;"
            "}"
        );

        // DASHBOARD BUTTON
        if (item == "Dashboard")
        {
            connect(button, &QPushButton::clicked,
                    this, [this]()
            {
                RoleManager::setRole(UserRole::Instructor);
                viewStack->setCurrentIndex(0);
            });
        }
        // MANAGE ORDERS BUTTON
        if (item == "Manage Orders")
        {
            connect(button, &QPushButton::clicked,
                    this, [this]()
            {
                QDialog *dialog = new QDialog(this);

                dialog->setWindowTitle("Manage Orders");
                dialog->resize(850, 450);

                QVBoxLayout *dialogLayout =
                    new QVBoxLayout(dialog);

                QLabel *title =
                    new QLabel("Delivery Order Management");

                title->setStyleSheet(
                    "font-size: 20px;"
                    "font-weight: bold;"
                    "color: #172554;");

                dialogLayout->addWidget(title);

                QTableWidget *table = new QTableWidget(dialog);

                table->setColumnCount(5);

                table->setHorizontalHeaderLabels(
                    QStringList()
                    << "Order ID"
                    << "Customer ID"
                    << "Delivery Node"
                    << "Assigned Driver"
                    << "Status");

                table->horizontalHeader()->setSectionResizeMode(
                    QHeaderView::Stretch);

                table->setEditTriggers(
                    QAbstractItemView::NoEditTriggers);

                table->setSelectionBehavior(
                    QAbstractItemView::SelectRows);

                dialogLayout->addWidget(table);

                // Refresh order information
                auto refreshOrders = [this, table]()
                {
                    const QVector<Order> &orders =
                        mapWidget->getOrders();

                    const QVector<Driver> &drivers =
                        mapWidget->getDrivers();

                    table->setRowCount(0);

                    for (const Order &order : orders)
                    {
                        QString driverName = "Not Assigned";

                        for (const Driver &driver : drivers)
                        {
                            if (driver.id == order.assignedDriverId)
                            {
                                driverName = driver.name;
                                break;
                            }
                        }

                        int row = table->rowCount();
                        table->insertRow(row);

                        table->setItem(row, 0,
                            new QTableWidgetItem(
                                QString::number(order.orderId)));

                        table->setItem(row, 1,
                            new QTableWidgetItem(
                                QString::number(order.customerId)));

                        table->setItem(row, 2,
                            new QTableWidgetItem(
                                QString::number(order.deliveryNode)));

                        table->setItem(row, 3,
                            new QTableWidgetItem(driverName));

                        table->setItem(row, 4,
                            new QTableWidgetItem(
                                getOrderStatus(order.status)));
                    }
                };

                // Initial order display
                refreshOrders();

                QPushButton *refreshButton =
                    new QPushButton("Refresh Orders");

                QPushButton *closeButton =
                    new QPushButton("Close");

                QHBoxLayout *buttonLayout =
                    new QHBoxLayout;

                buttonLayout->addWidget(refreshButton);
                buttonLayout->addWidget(closeButton);

                dialogLayout->addLayout(buttonLayout);

                connect(refreshButton,
                        &QPushButton::clicked,
                        dialog,
                        refreshOrders);

                connect(closeButton,
                        &QPushButton::clicked,
                        dialog,
                        &QDialog::accept);

                dialog->exec();
                dialog->deleteLater();
            });
        }

        // DELIVERY AGENTS BUTTON
        if (item == "Delivery Agents")
        {
            connect(button, &QPushButton::clicked,
                    this, [this]()
            {
                QDialog *dialog = new QDialog(this);

                dialog->setWindowTitle("Delivery Agent Management");
                dialog->resize(850, 450);

                QVBoxLayout *dialogLayout =
                    new QVBoxLayout(dialog);

                QLabel *title =
                    new QLabel("Delivery Agent Information");

                title->setStyleSheet(
                    "font-size: 20px;"
                    "font-weight: bold;"
                    "color: #172554;");

                dialogLayout->addWidget(title);

                QTableWidget *table = new QTableWidget(dialog);

                table->setColumnCount(6);

                table->setHorizontalHeaderLabels(
                    QStringList()
                    << "Driver ID"
                    << "Driver Name"
                    << "Vehicle"
                    << "Status"
                    << "Capacity"
                    << "Position");

                table->horizontalHeader()->setSectionResizeMode(
                    QHeaderView::Stretch);

                table->setEditTriggers(
                    QAbstractItemView::NoEditTriggers);

                table->setSelectionBehavior(
                    QAbstractItemView::SelectRows);

                dialogLayout->addWidget(table);

                // Refresh driver information
                auto refreshDrivers = [this, table]()
                {
                    const QVector<Driver> &drivers =
                        mapWidget->getDrivers();

                    table->setRowCount(0);

                    for (const Driver &driver : drivers)
                    {
                        int row = table->rowCount();
                        table->insertRow(row);

                        table->setItem(row, 0,
                            new QTableWidgetItem(
                                QString::number(driver.id)));

                        table->setItem(row, 1,
                            new QTableWidgetItem(driver.name));

                        table->setItem(row, 2,
                            new QTableWidgetItem(
                                getVehicleName(driver.vehicleType)));

                        table->setItem(row, 3,
                            new QTableWidgetItem(
                                getDriverStatus(driver.status)));

                        table->setItem(row, 4,
                            new QTableWidgetItem(
                                QString::number(driver.maxCapacity)));

                        QString position =
                            QString("(%1, %2)")
                            .arg(driver.position.x(), 0, 'f', 1)
                            .arg(driver.position.y(), 0, 'f', 1);

                        table->setItem(row, 5,
                            new QTableWidgetItem(position));
                    }
                };

                // Initial display
                refreshDrivers();

                QPushButton *refreshButton =
                    new QPushButton("Refresh Agents");

                QPushButton *closeButton =
                    new QPushButton("Close");

                QHBoxLayout *buttonLayout =
                    new QHBoxLayout;

                buttonLayout->addWidget(refreshButton);
                buttonLayout->addWidget(closeButton);

                dialogLayout->addLayout(buttonLayout);

                connect(refreshButton,
                        &QPushButton::clicked,
                        dialog,
                        refreshDrivers);

                connect(closeButton,
                        &QPushButton::clicked,
                        dialog,
                        &QDialog::accept);

                dialog->exec();
                dialog->deleteLater();
            });
        }
        // DISPATCH ORDERS BUTTON
        if (item == "Dispatch Orders")
        {
            connect(button, &QPushButton::clicked,
                    this, [this]()
            {
                QDialog *dialog = new QDialog(this);

                dialog->setWindowTitle("Dispatch Orders");
                dialog->resize(850, 450);

                QVBoxLayout *dialogLayout =
                    new QVBoxLayout(dialog);

                QLabel *title =
                    new QLabel("Order Dispatch Queue");

                title->setStyleSheet(
                    "font-size: 20px;"
                    "font-weight: bold;"
                    "color: #172554;");

                dialogLayout->addWidget(title);

                QTableWidget *table =
                    new QTableWidget(dialog);

                table->setColumnCount(5);

                table->setHorizontalHeaderLabels(
                    QStringList()
                    << "Order ID"
                    << "Customer ID"
                    << "Delivery Node"
                    << "Assigned Driver"
                    << "Dispatch Status");

                table->horizontalHeader()->setSectionResizeMode(
                    QHeaderView::Stretch);

                table->setEditTriggers(
                    QAbstractItemView::NoEditTriggers);

                table->setSelectionBehavior(
                    QAbstractItemView::SelectRows);

                dialogLayout->addWidget(table);

                QLabel *summaryLabel =
                    new QLabel(dialog);

                dialogLayout->addWidget(summaryLabel);

                // Refresh dispatch queue
                auto refreshQueue = [this, table, summaryLabel]()
                {
                    const QVector<Order> &orders =
                        mapWidget->getOrders();

                    const QVector<Driver> &drivers =
                        mapWidget->getDrivers();

                    table->setRowCount(0);

                    int pending = 0;
                    int assigned = 0;
                    int delivered = 0;

                    for (const Order &order : orders)
                    {
                        QString driverName = "Not Assigned";

                        for (const Driver &driver : drivers)
                        {
                            if (driver.id == order.assignedDriverId)
                            {
                                driverName = driver.name;
                                break;
                            }
                        }

                        QString status =
                            getOrderStatus(order.status);

                        if (status.compare("Pending",
                                           Qt::CaseInsensitive) == 0)
                            pending++;
                        else if (status.compare("Delivered",
                                                Qt::CaseInsensitive) == 0)
                            delivered++;
                        else
                            assigned++;

                        int row = table->rowCount();
                        table->insertRow(row);

                        table->setItem(row, 0,
                            new QTableWidgetItem(
                                QString::number(order.orderId)));

                        table->setItem(row, 1,
                            new QTableWidgetItem(
                                QString::number(order.customerId)));

                        table->setItem(row, 2,
                            new QTableWidgetItem(
                                QString::number(order.deliveryNode)));

                        table->setItem(row, 3,
                            new QTableWidgetItem(driverName));

                        table->setItem(row, 4,
                            new QTableWidgetItem(status));
                    }

                    summaryLabel->setText(
                        QString("Total Orders: %1    Pending: %2    "
                                "Assigned: %3    Delivered: %4")
                        .arg(orders.size())
                        .arg(pending)
                        .arg(assigned)
                        .arg(delivered));
                };

                refreshQueue();

                QPushButton *refreshButton =
                    new QPushButton("Refresh Queue");

                QPushButton *closeButton =
                    new QPushButton("Close");

                QHBoxLayout *buttonLayout =
                    new QHBoxLayout;

                buttonLayout->addWidget(refreshButton);
                buttonLayout->addWidget(closeButton);

                dialogLayout->addLayout(buttonLayout);

                connect(refreshButton,
                        &QPushButton::clicked,
                        dialog,
                        refreshQueue);

                connect(closeButton,
                        &QPushButton::clicked,
                        dialog,
                        &QDialog::accept);

                dialog->exec();
                dialog->deleteLater();
            });
        }

        // TRACK DELIVERIES BUTTON
        if (item == "Track Deliveries")
        {
            connect(button, &QPushButton::clicked,
                    this, [this]()
            {
                QDialog *dialog = new QDialog(this);

                dialog->setWindowTitle("Track Deliveries");
                dialog->resize(950, 450);

                QVBoxLayout *dialogLayout =
                    new QVBoxLayout(dialog);

                QLabel *title =
                    new QLabel("Live Delivery Tracking");

                title->setStyleSheet(
                    "font-size: 20px;"
                    "font-weight: bold;"
                    "color: #172554;");

                dialogLayout->addWidget(title);

                QTableWidget *table =
                    new QTableWidget(dialog);

                table->setColumnCount(7);

                table->setHorizontalHeaderLabels(
                    QStringList()
                    << "Order ID"
                    << "Customer ID"
                    << "Delivery Node"
                    << "Driver"
                    << "Vehicle"
                    << "Driver Position"
                    << "Status");

                table->horizontalHeader()->setSectionResizeMode(
                    QHeaderView::Stretch);

                table->setEditTriggers(
                    QAbstractItemView::NoEditTriggers);

                table->setSelectionBehavior(
                    QAbstractItemView::SelectRows);

                dialogLayout->addWidget(table);

                auto refreshTracking = [this, table]()
                {
                    const QVector<Order> &orders =
                        mapWidget->getOrders();

                    const QVector<Driver> &drivers =
                        mapWidget->getDrivers();

                    table->setRowCount(0);

                    for (const Order &order : orders)
                    {
                        QString driverName = "Not Assigned";
                        QString vehicleName = "-";
                        QString position = "-";

                        for (const Driver &driver : drivers)
                        {
                            if (driver.id == order.assignedDriverId)
                            {
                                driverName = driver.name;

                                vehicleName =
                                    getVehicleName(driver.vehicleType);

                                position =
                                    QString("(%1, %2)")
                                    .arg(driver.position.x(), 0, 'f', 1)
                                    .arg(driver.position.y(), 0, 'f', 1);

                                break;
                            }
                        }

                        int row = table->rowCount();
                        table->insertRow(row);

                        table->setItem(row, 0,
                            new QTableWidgetItem(
                                QString::number(order.orderId)));

                        table->setItem(row, 1,
                            new QTableWidgetItem(
                                QString::number(order.customerId)));

                        table->setItem(row, 2,
                            new QTableWidgetItem(
                                QString::number(order.deliveryNode)));

                        table->setItem(row, 3,
                            new QTableWidgetItem(driverName));

                        table->setItem(row, 4,
                            new QTableWidgetItem(vehicleName));

                        table->setItem(row, 5,
                            new QTableWidgetItem(position));

                        table->setItem(row, 6,
                            new QTableWidgetItem(
                                getOrderStatus(order.status)));
                    }
                };

                refreshTracking();

                QPushButton *refreshButton =
                    new QPushButton("Refresh Tracking");

                QPushButton *closeButton =
                    new QPushButton("Close");

                QHBoxLayout *buttonLayout =
                    new QHBoxLayout;

                buttonLayout->addWidget(refreshButton);
                buttonLayout->addWidget(closeButton);

                dialogLayout->addLayout(buttonLayout);

                connect(refreshButton,
                        &QPushButton::clicked,
                        dialog,
                        refreshTracking);

                connect(closeButton,
                        &QPushButton::clicked,
                        dialog,
                        &QDialog::accept);

                dialog->exec();
                dialog->deleteLater();
            });
        }


        // REPORTS BUTTON
        if (item == "Reports")
        {
            connect(button, &QPushButton::clicked,
                    this, [this]()
            {
                QDialog *dialog = new QDialog(this);

                dialog->setWindowTitle("Database Reports");
                dialog->resize(650, 500);

                QVBoxLayout *dialogLayout =
                    new QVBoxLayout(dialog);

                // Scrollable report area
                QScrollArea *scrollArea = new QScrollArea(dialog);
                scrollArea->setWidgetResizable(true);

                QTextEdit *reportText = new QTextEdit;
                reportText->setReadOnly(true);

                reportText->setPlainText(
                    databaseManager->getDatabaseReport()
                    + "\n\n"
                    + databaseManager->getDeliveryPerformanceReport());

                scrollArea->setWidget(reportText);
                dialogLayout->addWidget(scrollArea);

                // Buttons
                QHBoxLayout *buttonLayout = new QHBoxLayout;

                QPushButton *saveButton =
                    new QPushButton("Export CSV");

                QPushButton *closeButton =
                    new QPushButton("Close");

                buttonLayout->addWidget(saveButton);
                buttonLayout->addWidget(closeButton);

                dialogLayout->addLayout(buttonLayout);

                connect(saveButton, &QPushButton::clicked,
                        dialog, [this]()
                {
                    QString filePath =
                        QFileDialog::getSaveFileName(
                            this,
                            "Export Delivery Report",
                            "DeliveryReport.csv",
                            "CSV Files (*.csv)");

                    if (filePath.isEmpty())
                        return;

                    if (databaseManager->exportOrdersToCSV(filePath))
                    {
                        QMessageBox::information(
                            this,
                            "Export Successful",
                            "Delivery report exported successfully!");
                    }
                    else
                    {
                        QMessageBox::warning(
                            this,
                            "Export Failed",
                            "Unable to export delivery report.");
                    }
                });

                connect(closeButton, &QPushButton::clicked,
                        dialog, &QDialog::accept);

                dialog->exec();
                dialog->deleteLater();
            });
        }


        sideLayout->addWidget(button);
    }

    sideLayout->addStretch();

    QLabel *footer = new QLabel("Simulation v1.0");
    footer->setStyleSheet("color: white; padding: 15px;");
    sideLayout->addWidget(footer);

    // --------------------------------------------------
    // MAIN CONTENT
    // --------------------------------------------------

    QWidget *content = new QWidget;
    content->setStyleSheet("background-color: #F1F5F9;");

    QVBoxLayout *mainLayout = new QVBoxLayout(content);

    mainLayout->setContentsMargins(20, 20, 20, 20);
    mainLayout->setSpacing(15);

    QLabel *heading =
        new QLabel("Delivery Dispatch Dashboard");

    heading->setStyleSheet(
        "font-size: 25px;"
        "font-weight: bold;"
        "color: #172554;");

    mainLayout->addWidget(heading);

    QLabel *subtitle = new QLabel(
        "Town Simulation | Driver Management | "
        "Route Optimization");

    subtitle->setStyleSheet(
        "color: #64748B;"
        "font-size: 13px;");

    mainLayout->addWidget(subtitle);

    // --------------------------------------------------
    // ROLE SELECTION
    // --------------------------------------------------

    QHBoxLayout *roleLayout = new QHBoxLayout;

    QLabel *roleLabel = new QLabel("Select Role:");

    roleComboBox = new QComboBox;

    roleComboBox->addItem("Instructor");
    roleComboBox->addItem("Driver");
    roleComboBox->addItem("Customer");

    roleComboBox->setMinimumWidth(160);
    roleComboBox->setMinimumHeight(32);

    roleComboBox->setStyleSheet(
        "QComboBox {"
        "background-color: white;"
        "border: 1px solid #CBD5E1;"
        "border-radius: 5px;"
        "padding: 5px;"
        "}");

    roleLayout->addWidget(roleLabel);
    roleLayout->addWidget(roleComboBox);
    roleLayout->addStretch();

    mainLayout->addLayout(roleLayout);

    // --------------------------------------------------
    // STACKED ROLE VIEWS
    // --------------------------------------------------

    viewStack = new QStackedWidget;

    instructorPage = new QWidget;

    QScrollArea *instructorScroll = new QScrollArea;
    instructorScroll->setWidgetResizable(true);
    instructorScroll->setFrameShape(QFrame::NoFrame);
    instructorScroll->setWidget(instructorPage);

    driverPage = new QWidget;
    customerPage = new QWidget;

    viewStack->addWidget(instructorScroll);
    viewStack->addWidget(driverPage);
    viewStack->addWidget(customerPage);

    mainLayout->addWidget(viewStack, 1);

    rootLayout->addWidget(sidebar);
    rootLayout->addWidget(content, 1);

    // --------------------------------------------------
    // CREATE MAP AND ROLE VIEWS
    // --------------------------------------------------

    mapWidget = new DispatchMapWidget(this);
    connect(mapWidget,
            &DispatchMapWidget::networkUpdateReady,
            networkServer,
            &NetworkServer::broadcastMessage);


    createInstructorView();
    createDriverView();
    createCustomerView();
    connect(
        generateButton,
        &QPushButton::clicked,
        this,
        &MainWindow::generateNewTown);
    // --------------------------------------------------
    // CONNECT ROLE SELECTION
    // --------------------------------------------------

    connect(
        roleComboBox,
        static_cast<void (QComboBox::*)(int)>(
            &QComboBox::currentIndexChanged),
        this,
        &MainWindow::changeRole);

    // --------------------------------------------------
    // CONNECT LIVE SIMULATION UPDATES
    // --------------------------------------------------

    connect(
        mapWidget,
        &DispatchMapWidget::dashboardUpdated,
        this,
        [this](int total, int pending,
               int delivered, int activeDrivers)
    {
        orderLabel->setText(
            QString("Total Orders: %1").arg(total));

        driverLabel->setText(
            QString("Active Drivers: %1").arg(activeDrivers));

        warehouseLabel->setText(
            QString("Delivered: %1 | Pending: %2")
            .arg(delivered)
            .arg(pending));

        updateDriverView(driverComboBox->currentIndex());
        updateCustomerView(customerComboBox->currentIndex());
        updateAnalytics();

        saveSimulationToDatabase(databaseManager, mapWidget);
    });
    // Refresh views when driver information changes
    connect(
        mapWidget,
        &DispatchMapWidget::driverInfoUpdated,
        this,
        [this](const QString &)
    {
        updateDriverView(driverComboBox->currentIndex());
        updateCustomerView(customerComboBox->currentIndex());
        updateAnalytics();

        saveSimulationToDatabase(databaseManager, mapWidget);
    });

    // --------------------------------------------------
    // GENERATE NEW TOWN BUTTON
    // --------------------------------------------------



    // Initial simulation
    mapWidget->generateTown();

    saveSimulationToDatabase(databaseManager, mapWidget);

    updateAnalytics();
    updateDeliveryHistory();

    updateOptimizationSummary();

    updateDriverView(0);
    updateCustomerView(0);

    // --------------------------------------------------
    // DRIVER INFORMATION DOCK
    // --------------------------------------------------

    QDockWidget *driverDock =
        new QDockWidget("Driver Information", this);

    QLabel *driverInfoLabel = new QLabel;

    driverInfoLabel->setAlignment(
        Qt::AlignTop | Qt::AlignLeft);

    driverInfoLabel->setMargin(10);
    driverInfoLabel->setMinimumWidth(230);

    driverDock->setWidget(driverInfoLabel);

    addDockWidget(Qt::RightDockWidgetArea, driverDock);

    connect(
        mapWidget,
        &DispatchMapWidget::driverInfoUpdated,
        driverInfoLabel,
        &QLabel::setText);

    setStyleSheet(
        "QMainWindow {"
        "background-color: #F1F5F9;"
        "}");
}

// --------------------------------------------------
// INSTRUCTOR VIEW
// --------------------------------------------------

void MainWindow::createInstructorView()
{

    QVBoxLayout *layout = new QVBoxLayout(instructorPage);

    // Summary cards
    QGridLayout *cardLayout = new QGridLayout;

    auto createCard = [](
        const QString &title,
        const QString &value,
        const QString &color,
        QLabel **valueLabel)
    {
        QFrame *card = new QFrame;
        card->setMinimumHeight(95);

        card->setStyleSheet(
            "background-color: white;"
            "border: 1px solid #E2E8F0;"
            "border-radius: 8px;");

        QVBoxLayout *cardBox = new QVBoxLayout(card);

        QLabel *name = new QLabel(title);
        QLabel *number = new QLabel(value);

        number->setStyleSheet(
            "font-size: 26px;"
            "font-weight: bold;"
            "color: " + color + ";");

        *valueLabel = number;

        cardBox->addWidget(name);
        cardBox->addWidget(number);

        return card;
    };

    cardLayout->addWidget(
        createCard("Total Orders", "0",
                   "#2563EB", &orderLabel), 0, 0);

    cardLayout->addWidget(
        createCard("Active Drivers", "0",
                   "#16A34A", &driverLabel), 0, 1);

    cardLayout->addWidget(
        createCard("Delivery Status", "0",
                   "#D97706", &warehouseLabel), 0, 2);

    layout->addLayout(cardLayout);

    // Optimization summary
    QFrame *optimizationFrame = new QFrame;

    optimizationFrame->setStyleSheet(
        "background-color: white;"
        "border: 1px solid #E2E8F0;"
        "border-radius: 8px;");

    QVBoxLayout *optimizationLayout =
        new QVBoxLayout(optimizationFrame);

    QLabel *optimizationTitle =
        new QLabel("Optimization Summary");

    optimizationTitle->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
        "color: #172554;"
        "border: none;");

    optimizationLayout->addWidget(optimizationTitle);

    QGridLayout *optimizationGrid = new QGridLayout;

    assignedOrdersLabel =
        new QLabel("Assigned Orders: 0");

    totalTimeLabel =
        new QLabel("Total Travel Time: 0");

    totalDistanceLabel =
        new QLabel("Total Distance: 0");

    totalCostLabel =
        new QLabel("Total Running Cost: 0");

    optimizationGrid->addWidget(assignedOrdersLabel, 0, 0);
    optimizationGrid->addWidget(totalTimeLabel, 0, 1);
    optimizationGrid->addWidget(totalDistanceLabel, 1, 0);
    optimizationGrid->addWidget(totalCostLabel, 1, 1);

    optimizationLayout->addLayout(optimizationGrid);

    layout->addWidget(optimizationFrame);
    // Visual Analytics Dashboard
    analyticsWidget = new AnalyticsWidget(this);
    // Database Reports Button
    layout->addWidget(analyticsWidget);
    // Delivery History Section

    QLabel *historyTitle = new QLabel("Delivery History");

    historyTitle->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
        "color: #172554;");

    layout->addWidget(historyTitle);

    // Status filter

    historyFilter = new QComboBox;

    historyFilter->addItems(QStringList()
                            << "All"
                            << "Pending"
                            << "Assigned"
                            << "Delivered");

    historyFilter->setMinimumHeight(32);

    layout->addWidget(historyFilter);
    QPushButton *exportHistoryButton =
        new QPushButton("Export History CSV");

    exportHistoryButton->setMinimumHeight(35);

    layout->addWidget(exportHistoryButton);

    connect(
        exportHistoryButton,
        &QPushButton::clicked,
        this,
        [this]()
    {
        QString filePath = QFileDialog::getSaveFileName(
            this,
            "Export Delivery History",
            "DeliveryHistory.csv",
            "CSV Files (*.csv)");

        if (filePath.isEmpty())
            return;

        QFile file(filePath);

        if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        {
            QMessageBox::warning(
                this,
                "Export Failed",
                "Unable to create CSV file.");
            return;
        }

        QTextStream out(&file);

        out << "Order ID,Customer ID,Delivery Node,"
               "Assigned Driver,Status\n";

        for (int row = 0; row < historyTable->rowCount(); row++)
        {
            for (int column = 0; column < 5; column++)
            {
                QString value =
                    historyTable->item(row, column)->text();

                value.replace("\"", "\"\"");

                out << "\"" << value << "\"";

                if (column < 4)
                    out << ",";
            }

            out << "\n";
        }

        file.close();

        QMessageBox::information(
            this,
            "Export Successful",
            "Delivery history exported successfully!");
    });
    // Delivery history table

    historyTable = new QTableWidget;

    historyTable->setColumnCount(5);

    historyTable->setHorizontalHeaderLabels(
        QStringList()
        << "Order ID"
        << "Customer ID"
        << "Delivery Node"
        << "Assigned Driver"
        << "Status");

    historyTable->horizontalHeader()->setSectionResizeMode(
        QHeaderView::Stretch);

    historyTable->setEditTriggers(
        QAbstractItemView::NoEditTriggers);

    historyTable->setSelectionBehavior(
        QAbstractItemView::SelectRows);

    historyTable->setMinimumHeight(120);
    historyTable->setMaximumHeight(300);

    layout->addWidget(historyTable);

    // Filter updates

    connect(
        historyFilter,
        &QComboBox::currentTextChanged,
        this,
        [this](const QString &)
    {
        updateDeliveryHistory();
    });
    QPushButton *reportButton =
        new QPushButton("View Database Reports");

    reportButton->setMinimumHeight(40);

    reportButton->setStyleSheet(
        "QPushButton {"
        "background-color: #16A34A;"
        "color: white;"
        "border-radius: 5px;"
        "padding: 8px;"
        "font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "background-color: #15803D;"
        "}");

    layout->addWidget(reportButton);

    connect(reportButton, &QPushButton::clicked,
            this, [this]()
    {
        QDialog *dialog = new QDialog(this);

        dialog->setWindowTitle("Database Reports");
        dialog->resize(550, 500);

        QVBoxLayout *dialogLayout =
            new QVBoxLayout(dialog);

        QTextEdit *reportText = new QTextEdit(dialog);

        reportText->setReadOnly(true);

        reportText->setPlainText(
            databaseManager->generateDatabaseReport());

        dialogLayout->addWidget(reportText);

        QPushButton *closeButton =
            new QPushButton("Close");

        dialogLayout->addWidget(closeButton);

        connect(closeButton, &QPushButton::clicked,
                dialog, &QDialog::accept);

        dialog->exec();

        dialog->deleteLater();
    });

    // Map header
    QHBoxLayout *mapHeader = new QHBoxLayout;

    QLabel *mapTitle =
        new QLabel("Randomly Generated Town");

    mapTitle->setStyleSheet(
        "font-size: 18px;"
        "font-weight: bold;"
        "color: #172554;");

    generateButton =
        new QPushButton("Generate New Town");

    generateButton->setMinimumHeight(35);

    generateButton->setStyleSheet(
        "QPushButton {"
        "background-color: #2563EB;"
        "color: white;"
        "border-radius: 5px;"
        "padding: 8px 15px;"
        "font-weight: bold;"
        "}"
        "QPushButton:hover {"
        "background-color: #1D4ED8;"
        "}");

    mapHeader->addWidget(mapTitle);
    mapHeader->addStretch();
    mapHeader->addWidget(generateButton);

    layout->addLayout(mapHeader);

    // Map widget
    mapWidget->setStyleSheet(
        "background-color: white;"
        "border: 1px solid #CBD5E1;"
        "border-radius: 8px;");

    mapWidget->setMinimumHeight(300);
    layout->addWidget(mapWidget, 2);
}

// --------------------------------------------------
// DRIVER VIEW
// --------------------------------------------------

void MainWindow::createDriverView()
{
    QVBoxLayout *layout = new QVBoxLayout(driverPage);

    QLabel *title = new QLabel("Driver Dashboard");

    title->setStyleSheet(
        "font-size: 22px;"
        "font-weight: bold;"
        "color: #172554;");

    layout->addWidget(title);

    QLabel *selectLabel = new QLabel("Select Driver:");

    driverComboBox = new QComboBox;

    driverComboBox->setMinimumHeight(35);

    layout->addWidget(selectLabel);
    layout->addWidget(driverComboBox);

    driverDetailsLabel = new QLabel;

    driverDetailsLabel->setAlignment(Qt::AlignTop);

    driverDetailsLabel->setWordWrap(true);
    driverDetailsLabel->setMinimumHeight(250);

    driverDetailsLabel->setStyleSheet(
        "background-color: white;"
        "border: 1px solid #CBD5E1;"
        "border-radius: 8px;"
        "padding: 20px;"
        "font-size: 15px;");

    layout->addWidget(driverDetailsLabel);
    layout->addStretch();

    // Populate driver selection
    const QVector<Driver> &drivers = mapWidget->getDrivers();

    for (const Driver &driver : drivers)
    {
        driverComboBox->addItem(
            driver.name,
            driver.id);
    }

    connect(
        driverComboBox,
        static_cast<void (QComboBox::*)(int)>(
            &QComboBox::currentIndexChanged),
        this,
        &MainWindow::updateDriverView);
}

// --------------------------------------------------
// CUSTOMER VIEW
// --------------------------------------------------

void MainWindow::createCustomerView()
{
    QVBoxLayout *layout = new QVBoxLayout(customerPage);

    QLabel *title = new QLabel("Customer Delivery Tracking");

    title->setStyleSheet(
        "font-size: 22px;"
        "font-weight: bold;"
        "color: #172554;");

    layout->addWidget(title);

    QLabel *selectLabel = new QLabel("Select Order:");

    customerComboBox = new QComboBox;

    customerComboBox->setMinimumHeight(35);

    layout->addWidget(selectLabel);
    layout->addWidget(customerComboBox);

    customerDetailsLabel = new QLabel;

    customerDetailsLabel->setAlignment(Qt::AlignTop);
    customerDetailsLabel->setWordWrap(true);
    customerDetailsLabel->setMinimumHeight(250);

    customerDetailsLabel->setStyleSheet(
        "background-color: white;"
        "border: 1px solid #CBD5E1;"
        "border-radius: 8px;"
        "padding: 20px;"
        "font-size: 15px;");

    layout->addWidget(customerDetailsLabel);
    layout->addStretch();

    // Populate customer order selection
    const QVector<Order> &orders = mapWidget->getOrders();

    for (const Order &order : orders)
    {
        customerComboBox->addItem(
            QString("Order %1").arg(order.orderId),
            order.orderId);
    }

    connect(
        customerComboBox,
        static_cast<void (QComboBox::*)(int)>(
            &QComboBox::currentIndexChanged),
        this,
        &MainWindow::updateCustomerView);
}

// --------------------------------------------------
// CHANGE ROLE
// --------------------------------------------------

void MainWindow::changeRole(int index)
{
    if (index == 0)
    {
        RoleManager::setRole(UserRole::Instructor);
        viewStack->setCurrentIndex(0);
    }
    else if (index == 1)
    {
        RoleManager::setRole(UserRole::Driver);
        viewStack->setCurrentWidget(driverPage);
        updateDriverView(driverComboBox->currentIndex());
    }
    else if (index == 2)
    {
        RoleManager::setRole(UserRole::Customer);
        viewStack->setCurrentWidget(customerPage);
        updateCustomerView(customerComboBox->currentIndex());
    }
}

// --------------------------------------------------
// UPDATE DRIVER VIEW
// --------------------------------------------------

void MainWindow::updateDriverView(int index)
{
    if (index < 0 || driverDetailsLabel == nullptr)
        return;

    int driverId = driverComboBox->itemData(index).toInt();

    const QVector<Driver> &drivers = mapWidget->getDrivers();
    const QVector<Order> &orders = mapWidget->getOrders();

    for (const Driver &driver : drivers)
    {
        if (driver.id != driverId)
            continue;

        QString details;

        details += "<h2>Driver Information</h2>";

        details += QString("<b>Name:</b> %1<br>")
                   .arg(driver.name);

        details += QString("<b>Vehicle:</b> %1<br>")
                   .arg(getVehicleName(driver.vehicleType));

        details += QString("<b>Status:</b> %1<br>")
                   .arg(getDriverStatus(driver.status));

        details += QString("<b>Current Position:</b> (%1, %2)<br>")
                   .arg(driver.position.x(), 0, 'f', 1)
                   .arg(driver.position.y(), 0, 'f', 1);

        details += QString("<b>Maximum Capacity:</b> %1<br><br>")
                   .arg(driver.maxCapacity);

        details += "<h3>Assigned Orders</h3>";

        int assignedCount = 0;
        int deliveredCount = 0;

        for (const Order &order : orders)
        {
            if (order.assignedDriverId == driver.id)
            {
                assignedCount++;

                if (order.status == OrderStatus::Delivered)
                    deliveredCount++;

                details += QString(
                    "Order %1 - %2<br>")
                    .arg(order.orderId)
                    .arg(getOrderStatus(order.status));
            }
        }

        if (assignedCount == 0)
            details += "No orders assigned.<br>";

        details += QString(
            "<br><b>Total Assigned:</b> %1<br>"
            "<b>Delivered:</b> %2<br>")
            .arg(assignedCount)
            .arg(deliveredCount);

        // Find next pending delivery
        int nextNode = -1;

        for (const Order &order : orders)
        {
            if (order.assignedDriverId == driver.id &&
                order.status == OrderStatus::Assigned)
            {
                nextNode = order.deliveryNode;
                break;
            }
        }

        details += "<br><b>Next Destination:</b> ";

        if (nextNode >= 0)
        {
            details += QString("Road Node %1").arg(nextNode);
        }
        else
        {
            details += "No pending destination";
        }

        driverDetailsLabel->setText(details);

        return;
    }

    driverDetailsLabel->setText("Driver not found.");
}

// --------------------------------------------------
// UPDATE CUSTOMER VIEW
// --------------------------------------------------

void MainWindow::updateCustomerView(int index)
{
    if (index < 0 || customerDetailsLabel == nullptr)
        return;

    int orderId = customerComboBox->itemData(index).toInt();

    const QVector<Order> &orders = mapWidget->getOrders();
    const QVector<Driver> &drivers = mapWidget->getDrivers();

    for (const Order &order : orders)
    {
        if (order.orderId != orderId)
            continue;

        QString details;

        details += "<h2>Delivery Information</h2>";

        details += QString("<b>Order ID:</b> %1<br>")
                   .arg(order.orderId);

        details += QString("<b>Customer ID:</b> %1<br>")
                   .arg(order.customerId);

        details += QString("<b>Delivery Node:</b> %1<br>")
                   .arg(order.deliveryNode);

        details += QString("<b>Delivery Status:</b> %1<br><br>")
                   .arg(getOrderStatus(order.status));

        details += "<h3>Driver Information</h3>";

        bool driverFound = false;

        for (const Driver &driver : drivers)
        {
            if (driver.id == order.assignedDriverId)
            {
                driverFound = true;

                details += QString("<b>Driver:</b> %1<br>")
                           .arg(driver.name);

                details += QString("<b>Vehicle:</b> %1<br>")
                           .arg(getVehicleName(driver.vehicleType));

                details += QString("<b>Driver Status:</b> %1<br>")
                           .arg(getDriverStatus(driver.status));

                details += QString(
                    "<b>Live Driver Position:</b> (%1, %2)<br>")
                    .arg(driver.position.x(), 0, 'f', 1)
                    .arg(driver.position.y(), 0, 'f', 1);

                break;
            }
        }

        if (!driverFound)
        {
            details += "A driver has not been assigned yet.<br>";
        }

        customerDetailsLabel->setText(details);

        return;
    }

    customerDetailsLabel->setText("Order not found.");
}

// --------------------------------------------------
// OPTIMIZATION SUMMARY
// --------------------------------------------------

void MainWindow::updateOptimizationSummary()
{
    QVector<DriverRoute> routes =
        mapWidget->getPlannedRoutes();

    int assignedOrders = 0;

    double totalTime = 0.0;
    double totalDistance = 0.0;
    double totalCost = 0.0;

    for (const DriverRoute &route : routes)
    {
        assignedOrders += route.orderIds.size();

        totalTime += route.totalTime;
        totalDistance += route.totalDistance;
        totalCost += route.totalRunningCost;
    }

    assignedOrdersLabel->setText(
        QString("Assigned Orders: %1").arg(assignedOrders));

    totalTimeLabel->setText(
        QString("Total Travel Time: %1")
        .arg(totalTime, 0, 'f', 2));

    totalDistanceLabel->setText(
        QString("Total Distance: %1")
        .arg(totalDistance, 0, 'f', 2));

    totalCostLabel->setText(
        QString("Total Running Cost: %1")
        .arg(totalCost, 0, 'f', 2));
}
void MainWindow::updateAnalytics()
{
    if (!mapWidget || !analyticsWidget)
        return;

    const QVector<Order> &orders =
        mapWidget->getOrders();

    const QVector<Driver> &drivers =
        mapWidget->getDrivers();

    int totalOrders = orders.size();
    int deliveredOrders = 0;

    for (const Order &order : orders)
    {
        if (order.status == OrderStatus::Delivered)
            deliveredOrders++;
    }

    QVector<DriverPerformance> performance;

    for (const Driver &driver : drivers)
    {
        DriverPerformance data;

        data.name = driver.name;
        data.assignedOrders = 0;
        data.deliveredOrders = 0;

        for (const Order &order : orders)
        {
            if (order.assignedDriverId == driver.id)
            {
                data.assignedOrders++;

                if (order.status == OrderStatus::Delivered)
                    data.deliveredOrders++;
            }
        }

        performance.append(data);
    }

    analyticsWidget->setStatistics(
        totalOrders,
        deliveredOrders,
        performance);
}

// --------------------------------------------------
// UPDATE DELIVERY HISTORY
// --------------------------------------------------

void MainWindow::updateDeliveryHistory()
{
    if (!mapWidget || !historyTable || !historyFilter)
        return;

    const QVector<Order> &orders =
        mapWidget->getOrders();

    const QVector<Driver> &drivers =
        mapWidget->getDrivers();

    QString selectedStatus = historyFilter->currentText();

    historyTable->setRowCount(0);

    for (const Order &order : orders)
    {
        QString status = getOrderStatus(order.status);

        // Apply status filter

        if (selectedStatus != "All" &&
            selectedStatus != status)
        {
            continue;
        }

        QString driverName = "Not Assigned";

        for (const Driver &driver : drivers)
        {
            if (driver.id == order.assignedDriverId)
            {
                driverName = driver.name;
                break;
            }
        }

        int row = historyTable->rowCount();

        historyTable->insertRow(row);

        historyTable->setItem(
            row, 0,
            new QTableWidgetItem(
                QString::number(order.orderId)));

        historyTable->setItem(
            row, 1,
            new QTableWidgetItem(
                QString::number(order.customerId)));

        historyTable->setItem(
            row, 2,
            new QTableWidgetItem(
                QString::number(order.deliveryNode)));

        historyTable->setItem(
            row, 3,
            new QTableWidgetItem(driverName));

        historyTable->setItem(
            row, 4,
            new QTableWidgetItem(status));
    }
}
// --------------------------------------------------
// GENERATE NEW TOWN
// --------------------------------------------------

void MainWindow::generateNewTown()
{
    mapWidget->generateTown();

    updateAnalytics();
    updateDeliveryHistory();

    saveSimulationToDatabase(databaseManager, mapWidget);

    updateOptimizationSummary();

    driverComboBox->clear();
    customerComboBox->clear();

    const QVector<Driver> &drivers = mapWidget->getDrivers();

    for (const Driver &driver : drivers)
    {
        driverComboBox->addItem(
            driver.name,
            driver.id);
    }

    const QVector<Order> &orders = mapWidget->getOrders();

    for (const Order &order : orders)
    {
        customerComboBox->addItem(
            QString("Order %1").arg(order.orderId),
            order.orderId);
    }

    updateDriverView(0);
    updateCustomerView(0);
}

