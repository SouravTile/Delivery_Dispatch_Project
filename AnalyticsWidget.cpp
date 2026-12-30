#include "analyticswidget.h"

#include <QPainter>
#include <QPaintEvent>
#include <QPen>
#include <QBrush>
#include <QFont>

AnalyticsWidget::AnalyticsWidget(QWidget *parent)
    : QWidget(parent),
      totalOrders(0),
      deliveredOrders(0)
{
    setMinimumSize(450, 260);
    setAutoFillBackground(true);
}

void AnalyticsWidget::setStatistics(
    int total,
    int delivered,
    const QVector<DriverPerformance> &driverData)
{
    totalOrders = total;
    deliveredOrders = delivered;
    drivers = driverData;

    update();
}

void AnalyticsWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);

    painter.setRenderHint(QPainter::Antialiasing);

    painter.fillRect(rect(), QColor("#f4f6f9"));

    int openOrders = totalOrders - deliveredOrders;

    if (openOrders < 0)
        openOrders = 0;

    // Dashboard title
    painter.setPen(QColor("#263238"));
    painter.setFont(QFont("Arial", 16, QFont::Bold));

    painter.drawText(
        20, 35,
        "DELIVERY ANALYTICS DASHBOARD");

    // Statistics cards
    int cardWidth = (width() - 60) / 3;

    QStringList labels;
    labels << "TOTAL ORDERS"
           << "DELIVERED"
           << "OPEN ORDERS";

    int values[] = {
        totalOrders,
        deliveredOrders,
        openOrders
    };

    QColor colors[] = {
        QColor("#3498db"),
        QColor("#27ae60"),
        QColor("#e67e22")
    };

    for (int i = 0; i < 3; i++)
    {
        QRect card(
            20 + i * (cardWidth + 10),
            55,
            cardWidth,
            85);

        painter.setBrush(Qt::white);
        painter.setPen(Qt::NoPen);
        painter.drawRoundedRect(card, 8, 8);

        painter.setPen(colors[i]);
        painter.setFont(QFont("Arial", 20, QFont::Bold));

        painter.drawText(
            card.adjusted(10, 10, -10, -30),
            Qt::AlignCenter,
            QString::number(values[i]));

        painter.setPen(QColor("#555555"));
        painter.setFont(QFont("Arial", 9, QFont::Bold));

        painter.drawText(
            card.adjusted(5, 50, -5, -5),
            Qt::AlignCenter,
            labels[i]);
    }

    // Delivery completion progress
    painter.setPen(QColor("#263238"));
    painter.setFont(QFont("Arial", 12, QFont::Bold));

    painter.drawText(
        20, 175,
        "DELIVERY COMPLETION");

    double percentage = 0.0;

    if (totalOrders > 0)
    {
        percentage =
            deliveredOrders * 100.0 / totalOrders;
    }

    QRect progressRect(20, 190, width() - 40, 22);

    painter.setBrush(QColor("#dfe6e9"));
    painter.setPen(Qt::NoPen);
    painter.drawRoundedRect(progressRect, 10, 10);

    QRect completedRect(
        20,
        190,
        static_cast<int>(
            (width() - 40) * percentage / 100.0),
        22);

    painter.setBrush(QColor("#27ae60"));
    painter.drawRoundedRect(completedRect, 10, 10);

    painter.setPen(QColor("#263238"));
    painter.setFont(QFont("Arial", 10, QFont::Bold));

    painter.drawText(
        20, 235,
        QString("Completion Rate: %1%")
            .arg(percentage, 0, 'f', 2));

    // Driver performance chart
    painter.setFont(QFont("Arial", 12, QFont::Bold));

    painter.drawText(
        20, 275,
        "DRIVER-WISE DELIVERY PERFORMANCE");

    int chartY = 295;
    int barHeight = 18;
    int gap = 35;

    for (int i = 0; i < drivers.size(); i++)
    {
        const DriverPerformance &driver = drivers[i];

        painter.setFont(QFont("Arial", 9));
        painter.setPen(QColor("#263238"));

        painter.drawText(
            20,
            chartY + i * gap + 13,
            driver.name);

        int assigned = driver.assignedOrders;
        int delivered = driver.deliveredOrders;

        int maxBarWidth = width() - 220;

        if (maxBarWidth < 50)
            maxBarWidth = 50;

        int barWidth = 0;

        if (assigned > 0)
        {
            barWidth = static_cast<int>(
                maxBarWidth * delivered /
                static_cast<double>(assigned));
        }

        painter.setBrush(QColor("#dfe6e9"));
        painter.setPen(Qt::NoPen);

        painter.drawRoundedRect(
            150,
            chartY + i * gap,
            maxBarWidth,
            barHeight,
            5,
            5);

        painter.setBrush(QColor("#3498db"));

        painter.drawRoundedRect(
            150,
            chartY + i * gap,
            barWidth,
            barHeight,
            5,
            5);

        painter.setPen(QColor("#263238"));

        painter.drawText(
            160 + maxBarWidth,
            chartY + i * gap + 14,
            QString("%1/%2")
                .arg(delivered)
                .arg(assigned));
    }
}
