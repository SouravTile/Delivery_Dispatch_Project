
#include "mainwindow.h"
#include "networkclient.h"
#include "livemapwidget.h"

#include <QLabel>
#include <QPushButton>
#include <QComboBox>
#include <QStackedWidget>
#include <QTableWidget>
#include <QHeaderView>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QWidget>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QJsonParseError>
#include <QTableWidgetItem>
#include <QStringList>
#include <QDebug>

// CONSTRUCTOR

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
      isConnected(false),
      lastRegisteredRole(""),
      lastRegisteredId(-1)
{
    setWindowTitle("Delivery Dispatch Client");
    resize(1100, 750);

    networkClient = new NetworkClient(this);

    QWidget *centralWidget = new QWidget(this);
    setCentralWidget(centralWidget);

    QVBoxLayout *mainLayout =
        new QVBoxLayout(centralWidget);

    QLabel *heading =
        new QLabel("DELIVERY DISPATCH SYSTEM");

    heading->setStyleSheet(
        "font-size: 23px;"
        "font-weight: bold;"
        "padding: 10px;"
    );

    connectionStatusLabel =
        new QLabel("Disconnected");

    connectButton =
        new QPushButton("Connect");

    disconnectButton =
        new QPushButton("Disconnect");

    disconnectButton->setEnabled(false);

    roleComboBox = new QComboBox();

    roleComboBox->addItem("Instructor");
    roleComboBox->addItem("Driver");
    roleComboBox->addItem("Customer");

    QHBoxLayout *topLayout =
        new QHBoxLayout();

    topLayout->addWidget(connectionStatusLabel);
    topLayout->addWidget(connectButton);
    topLayout->addWidget(disconnectButton);
    topLayout->addStretch();
    topLayout->addWidget(new QLabel("Select Role:"));
    topLayout->addWidget(roleComboBox);

    viewStack = new QStackedWidget();

    instructorPage = new QWidget();
    driverPage = new QWidget();
    customerPage = new QWidget();

    createInstructorView();
    createDriverView();
    createCustomerView();

    viewStack->addWidget(instructorPage);
    viewStack->addWidget(driverPage);
    viewStack->addWidget(customerPage);

    mainLayout->addWidget(heading);
    mainLayout->addLayout(topLayout);
    mainLayout->addWidget(viewStack);

    // CONNECT BUTTON

    connect(connectButton,
            &QPushButton::clicked,
            this,
            &MainWindow::connectToServer);

    // DISCONNECT BUTTON

    connect(disconnectButton,
            &QPushButton::clicked,
            this,
            &MainWindow::disconnectFromServer);

    // ROLE SELECTION

    connect(roleComboBox,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            &MainWindow::changeRole);

    // SERVER CONNECTED

    connect(networkClient,
            &NetworkClient::connected,
            this,
            [this]()
    {
        isConnected = true;

        connectionStatusLabel->setText("Connected");

        connectionStatusLabel->setStyleSheet(
            "color: green; font-weight: bold;");

        connectButton->setEnabled(false);
        disconnectButton->setEnabled(true);

        sendRegistration();
    });

    // SERVER DISCONNECTED

    connect(networkClient,
            &NetworkClient::disconnected,
            this,
            [this]()
    {
        isConnected = false;

        lastRegisteredRole = "";
        lastRegisteredId = -1;

        connectionStatusLabel->setText("Disconnected");

        connectionStatusLabel->setStyleSheet(
            "color: red; font-weight: bold;");

        connectButton->setEnabled(true);
        disconnectButton->setEnabled(false);
    });

    // SERVER MESSAGE

    connect(networkClient,
            &NetworkClient::messageReceived,
            this,
            &MainWindow::displayMessage);

    // DRIVER SELECTION

    connect(driverComboBox,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            [this](int index)
    {
        updateDriverView(index);
        sendRegistration();
    });

    // CUSTOMER SELECTION

    connect(customerComboBox,
            QOverload<int>::of(&QComboBox::currentIndexChanged),
            this,
            [this](int index)
    {
        updateCustomerView(index);
        sendRegistration();
    });
}

// INSTRUCTOR VIEW

void MainWindow::createInstructorView()
{
    QVBoxLayout *layout =
        new QVBoxLayout(instructorPage);

    QLabel *title =
        new QLabel("INSTRUCTOR DASHBOARD");

    title->setStyleSheet(
        "font-size: 18px; font-weight: bold;");

    liveMapWidget =
        new LiveMapWidget(this);

    QLabel *driverHeading =
        new QLabel("All Drivers");

    driverTable =
        new QTableWidget(0, 6);

    driverTable->setHorizontalHeaderLabels(
        QStringList()
        << "ID" << "Name" << "Vehicle"
        << "Status" << "X" << "Y");

    driverTable->horizontalHeader()
        ->setSectionResizeMode(QHeaderView::Stretch);

    QLabel *orderHeading =
        new QLabel("All Orders");

    orderTable =
        new QTableWidget(0, 4);

    orderTable->setHorizontalHeaderLabels(
        QStringList()
        << "Order ID" << "Customer ID"
        << "Driver ID" << "Status");

    orderTable->horizontalHeader()
        ->setSectionResizeMode(QHeaderView::Stretch);

    layout->addWidget(title);
    layout->addWidget(liveMapWidget, 3);
    layout->addWidget(driverHeading);
    layout->addWidget(driverTable, 1);
    layout->addWidget(orderHeading);
    layout->addWidget(orderTable, 1);
}

// DRIVER VIEW

void MainWindow::createDriverView()
{
    QVBoxLayout *layout =
        new QVBoxLayout(driverPage);

    QLabel *title =
        new QLabel("DRIVER DASHBOARD");

    title->setStyleSheet(
        "font-size: 18px; font-weight: bold;");

    driverComboBox = new QComboBox();

    driverDetailsLabel =
        new QLabel("Select a driver.");

    driverDetailsLabel->setStyleSheet(
        "font-size: 15px; padding: 10px;");

    layout->addWidget(title);
    layout->addWidget(new QLabel("Select Driver:"));
    layout->addWidget(driverComboBox);
    layout->addWidget(driverDetailsLabel);
    layout->addStretch();
}

// CUSTOMER VIEW

void MainWindow::createCustomerView()
{
    QVBoxLayout *layout =
        new QVBoxLayout(customerPage);

    QLabel *title =
        new QLabel("CUSTOMER DASHBOARD");

    title->setStyleSheet(
        "font-size: 18px; font-weight: bold;");

    customerComboBox = new QComboBox();

    customerDetailsLabel =
        new QLabel("Select a customer.");

    customerDetailsLabel->setStyleSheet(
        "font-size: 15px; padding: 10px;");

    layout->addWidget(title);
    layout->addWidget(new QLabel("Select Customer:"));
    layout->addWidget(customerComboBox);
    layout->addWidget(customerDetailsLabel);
    layout->addStretch();
}

// CHANGE ROLE

void MainWindow::changeRole(int index)
{
    viewStack->setCurrentIndex(index);

    sendRegistration();

    refreshRoleView();
}

// CONNECT TO SERVER

void MainWindow::connectToServer()
{
    networkClient->connectToServer(
        "127.0.0.1", 45454);
}

// DISCONNECT FROM SERVER

void MainWindow::disconnectFromServer()
{
    networkClient->disconnectFromServer();
}

// SEND REGISTRATION

void MainWindow::sendRegistration()
{
    if (!isConnected)
        return;

    QJsonObject registration;

    QString role =
        roleComboBox->currentText().toLower();

    int id = 0;

    if (role == "driver")
    {
        id = driverComboBox->currentData().toInt();

        if (id < 1)
            return;
    }
    else if (role == "customer")
    {
        id = customerComboBox->currentData().toInt();

        if (id < 1)
            return;
    }

    // Prevent duplicate registration

    if (role == lastRegisteredRole &&
        id == lastRegisteredId)
    {
        return;
    }

    registration["type"] = "register";
    registration["role"] = role;
    registration["id"] = id;

    QJsonDocument document(registration);

    networkClient->sendMessage(
        QString::fromUtf8(
            document.toJson(QJsonDocument::Compact)));

    lastRegisteredRole = role;
    lastRegisteredId = id;

    qDebug() << "Registration sent:"
             << role << id;
}

// RECEIVE JSON

void MainWindow::displayMessage(
    const QString &message)
{
    QJsonParseError error;

    QJsonDocument document =
        QJsonDocument::fromJson(
            message.toUtf8(), &error);

    if (error.error != QJsonParseError::NoError)
        return;

    if (!document.isObject())
        return;

    updateDashboard(document.object());
}

// UPDATE DASHBOARD

void MainWindow::updateDashboard(
    const QJsonObject &root)
{
    latestData = root;

    liveMapWidget->updateMap(root);

    QJsonArray drivers =
        root["drivers"].toArray();

    driverTable->setRowCount(drivers.size());

    int selectedDriverId = -1;

    if (driverComboBox->currentIndex() >= 0)
    {
        selectedDriverId =
            driverComboBox->currentData().toInt();
    }

    if (driverComboBox->count() != drivers.size())
    {
        driverComboBox->blockSignals(true);
        driverComboBox->clear();

        for (int i = 0; i < drivers.size(); i++)
        {
            QJsonObject driver =
                drivers[i].toObject();

            driverComboBox->addItem(
                driver["name"].toString(),
                driver["id"].toInt());
        }

        int index =
            driverComboBox->findData(selectedDriverId);

        if (index >= 0)
            driverComboBox->setCurrentIndex(index);

        driverComboBox->blockSignals(false);
    }

    for (int i = 0; i < drivers.size(); i++)
    {
        QJsonObject driver =
            drivers[i].toObject();

        driverTable->setItem(
            i, 0,
            new QTableWidgetItem(
                QString::number(driver["id"].toInt())));

        driverTable->setItem(
            i, 1,
            new QTableWidgetItem(
                driver["name"].toString()));

        driverTable->setItem(
            i, 2,
            new QTableWidgetItem(
                driver["vehicle"].toString()));

        driverTable->setItem(
            i, 3,
            new QTableWidgetItem(
                driver["status"].toString()));

        driverTable->setItem(
            i, 4,
            new QTableWidgetItem(
                QString::number(
                    driver["x"].toDouble(), 'f', 1)));

        driverTable->setItem(
            i, 5,
            new QTableWidgetItem(
                QString::number(
                    driver["y"].toDouble(), 'f', 1)));
    }

    QJsonArray orders =
        root["orders"].toArray();

    orderTable->setRowCount(orders.size());

    int selectedCustomerId = -1;

    if (customerComboBox->currentIndex() >= 0)
    {
        selectedCustomerId =
            customerComboBox->currentData().toInt();
    }

    if (customerComboBox->count() != orders.size())
    {
        customerComboBox->blockSignals(true);
        customerComboBox->clear();

        for (int i = 0; i < orders.size(); i++)
        {
            QJsonObject order =
                orders[i].toObject();

            customerComboBox->addItem(
                QString("Customer %1").arg(
                    order["customerId"].toInt()),
                order["customerId"].toInt());
        }

        int index =
            customerComboBox->findData(selectedCustomerId);

        if (index >= 0)
            customerComboBox->setCurrentIndex(index);

        customerComboBox->blockSignals(false);
    }

    for (int i = 0; i < orders.size(); i++)
    {
        QJsonObject order =
            orders[i].toObject();

        orderTable->setItem(
            i, 0,
            new QTableWidgetItem(
                QString::number(order["orderId"].toInt())));

        orderTable->setItem(
            i, 1,
            new QTableWidgetItem(
                QString::number(order["customerId"].toInt())));

        orderTable->setItem(
            i, 2,
            new QTableWidgetItem(
                QString::number(
                    order["assignedDriverId"].toInt())));

        orderTable->setItem(
            i, 3,
            new QTableWidgetItem(
                order["status"].toString()));
    }

    refreshRoleView();
}

// DRIVER DETAILS

void MainWindow::updateDriverView(int index)
{
    if (index < 0)
        return;

    QJsonArray drivers =
        latestData["drivers"].toArray();

    int driverId =
        driverComboBox->currentData().toInt();

    for (int i = 0; i < drivers.size(); i++)
    {
        QJsonObject driver =
            drivers[i].toObject();

        if (driver["id"].toInt() != driverId)
            continue;

        QString details;

        details += "Driver: "
            + driver["name"].toString() + "\n";

        details += "Vehicle: "
            + driver["vehicle"].toString() + "\n";

        details += "Status: "
            + driver["status"].toString() + "\n";

        details += "Current Position: ("
            + QString::number(
                driver["x"].toDouble(), 'f', 1)
            + ", "
            + QString::number(
                driver["y"].toDouble(), 'f', 1)
            + ")\n";

        details += "\nAssigned Orders:\n";

        QJsonArray orders =
            latestData["orders"].toArray();

        for (int j = 0; j < orders.size(); j++)
        {
            QJsonObject order =
                orders[j].toObject();

            if (order["assignedDriverId"].toInt()
                == driverId)
            {
                details += "Order "
                    + QString::number(
                        order["orderId"].toInt())
                    + " - "
                    + order["status"].toString()
                    + "\n";
            }
        }

        driverDetailsLabel->setText(details);
        return;
    }
}

// CUSTOMER DETAILS

void MainWindow::updateCustomerView(int index)
{
    if (index < 0)
        return;

    QJsonArray orders =
        latestData["orders"].toArray();

    int customerId =
        customerComboBox->currentData().toInt();

    for (int i = 0; i < orders.size(); i++)
    {
        QJsonObject order =
            orders[i].toObject();

        if (order["customerId"].toInt() != customerId)
            continue;

        QString details;

        details += "Customer ID: "
            + QString::number(customerId) + "\n";

        details += "Order ID: "
            + QString::number(
                order["orderId"].toInt()) + "\n";

        details += "Delivery Status: "
            + order["status"].toString() + "\n";

        int driverId =
            order["assignedDriverId"].toInt();

        details += "Assigned Driver ID: "
            + QString::number(driverId) + "\n";

        QJsonArray drivers =
            latestData["drivers"].toArray();

        for (int j = 0; j < drivers.size(); j++)
        {
            QJsonObject driver =
                drivers[j].toObject();

            if (driver["id"].toInt() == driverId)
            {
                details += "Driver Name: "
                    + driver["name"].toString() + "\n";

                details += "Vehicle: "
                    + driver["vehicle"].toString() + "\n";

                details += "Driver Position: ("
                    + QString::number(
                        driver["x"].toDouble(), 'f', 1)
                    + ", "
                    + QString::number(
                        driver["y"].toDouble(), 'f', 1)
                    + ")\n";
            }
        }

        customerDetailsLabel->setText(details);
        return;
    }
}

// REFRESH CURRENT ROLE

void MainWindow::refreshRoleView()
{
    if (viewStack->currentIndex() == 1)
    {
        updateDriverView(
            driverComboBox->currentIndex());
    }
    else if (viewStack->currentIndex() == 2)
    {
        updateCustomerView(
            customerComboBox->currentIndex());
    }
}
