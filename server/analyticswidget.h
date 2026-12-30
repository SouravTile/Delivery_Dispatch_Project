#ifndef ANALYTICSWIDGET_H
#define ANALYTICSWIDGET_H

#include <QWidget>
#include <QVector>
#include <QString>

struct DriverPerformance
{
    QString name;
    int assignedOrders;
    int deliveredOrders;
};

class AnalyticsWidget : public QWidget
{
    Q_OBJECT

public:
    explicit AnalyticsWidget(QWidget *parent = nullptr);

    void setStatistics(
        int totalOrders,
        int deliveredOrders,
        const QVector<DriverPerformance> &drivers);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    int totalOrders;
    int deliveredOrders;

    QVector<DriverPerformance> drivers;
};

#endif // ANALYTICSWIDGET_H
