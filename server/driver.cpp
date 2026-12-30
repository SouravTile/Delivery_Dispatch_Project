#include "driver.h"
#include <QVector>

// Add below the Driver structure
QVector<Driver> createDrivers(int warehouseNode)
{
    QVector<Driver> drivers;

    Driver walking = {
        1, "Walking Driver",
        VehicleType::Walking,
        DriverStatus::Available,
        warehouseNode, 1,
        4.0, 0.0, 0.0, false
    };

    Driver bike = {
        2, "2-Wheeler Driver",
        VehicleType::TwoWheeler,
        DriverStatus::Available,
        warehouseNode, 1,
        30.0, 0.0, 2.0, false
    };
    Driver truck = {
        3, "Truck Driver",
        VehicleType::Truck,
        DriverStatus::Available,
        warehouseNode, 8,
        30.0, 60.0, 8.0, true
    };

    drivers.append(walking);
    drivers.append(bike);
    drivers.append(truck);

    return drivers;
}
