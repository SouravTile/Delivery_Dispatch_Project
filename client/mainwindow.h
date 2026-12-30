
#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QJsonObject>

class NetworkClient;
class LiveMapWidget;
class QLabel;
class QPushButton;
class QComboBox;
class QStackedWidget;
class QTableWidget;
class QWidget;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

private slots:
    void connectToServer();
    void disconnectFromServer();
    void displayMessage(const QString &message);
    void changeRole(int index);
    void updateDriverView(int index);
    void updateCustomerView(int index);

private:
    void updateDashboard(const QJsonObject &root);
    void refreshRoleView();

    void createInstructorView();
    void createDriverView();
    void createCustomerView();
    void sendRegistration();

    NetworkClient *networkClient;

    QLabel *connectionStatusLabel;

    QPushButton *connectButton;
    QPushButton *disconnectButton;

    QComboBox *roleComboBox;
    QStackedWidget *viewStack;

    QWidget *instructorPage;
    QWidget *driverPage;
    QWidget *customerPage;

    LiveMapWidget *liveMapWidget;

    QTableWidget *driverTable;
    QTableWidget *orderTable;

    QComboBox *driverComboBox;
    QComboBox *customerComboBox;

    QLabel *driverDetailsLabel;
    QLabel *customerDetailsLabel;

    QJsonObject latestData;

    bool isConnected;
    QString lastRegisteredRole;
    int lastRegisteredId;
};

#endif
