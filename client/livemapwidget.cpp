#include "livemapwidget.h"

#include <QPainter>
#include <QPaintEvent>
#include <QJsonArray>
#include <QJsonObject>
#include <QPen>
#include <QBrush>

LiveMapWidget::LiveMapWidget(QWidget *parent)
    : QWidget(parent)
{
    setMinimumSize(650, 400);
    setStyleSheet("background-color: #F4F7FA;");
}

void LiveMapWidget::updateMap(const QJsonObject &data)
{
    liveData = data;
    update();
}

QPointF LiveMapWidget::scalePosition(
    const QPointF &position) const
{
    double scaleX = width() / 900.0;
    double scaleY = height() / 500.0;

    return QPointF(
        position.x() * scaleX,
        position.y() * scaleY
    );
}

QPointF LiveMapWidget::mapPosition(int nodeId) const
{
    // Street nodes: IDs 0 to 14.
    if (nodeId >= 0 && nodeId < 15)
    {
        int row = nodeId / 5;
        int column = nodeId % 5;

        double x = 100 + column * 175;
        double y = 130 + row * 130;

        return scalePosition(QPointF(x, y));
    }

    // Highway nodes: IDs 15 to 19.
    if (nodeId >= 15 && nodeId <= 19)
    {
        int column = nodeId - 15;

        double x = 100 + column * 175;

        return scalePosition(QPointF(x, 65));
    }

    return QPointF();
}

void LiveMapWidget::paintEvent(QPaintEvent *event)
{
    Q_UNUSED(event);

    QPainter painter(this);

    painter.setRenderHint(
        QPainter::Antialiasing);

    painter.fillRect(
        rect(),
        QColor("#F4F7FA"));

    drawRoads(painter);
    drawWarehouse(painter);
    drawHouses(painter);
    drawDrivers(painter);
}

void LiveMapWidget::drawRoads(QPainter &painter)
{
    painter.setPen(
        QPen(QColor("#B0BEC5"), 9));

    // Horizontal streets.
    for (int row = 0; row < 3; row++)
    {
        double y = 130 + row * 130;

        QPointF start = scalePosition(
            QPointF(100, y));

        QPointF end = scalePosition(
            QPointF(800, y));

        painter.drawLine(start, end);
    }

    // Vertical streets.
    for (int column = 0; column < 5; column++)
    {
        double x = 100 + column * 175;

        QPointF start = scalePosition(
            QPointF(x, 130));

        QPointF end = scalePosition(
            QPointF(x, 390));

        painter.drawLine(start, end);
    }

    // Highway.
    painter.setPen(
        QPen(QColor("#455A64"), 13));

    painter.drawLine(
        scalePosition(QPointF(100, 65)),
        scalePosition(QPointF(800, 65)));

    // Highway connecting roads.
    painter.setPen(
        QPen(QColor("#78909C"), 7));

    for (int column = 0; column < 5; column++)
    {
        double x = 100 + column * 175;

        painter.drawLine(
            scalePosition(QPointF(x, 65)),
            scalePosition(QPointF(x, 130)));
    }
}

void LiveMapWidget::drawWarehouse(QPainter &painter)
{
    QPointF position =
        scalePosition(QPointF(450, 260));

    painter.setBrush(QColor("#1565C0"));
    painter.setPen(Qt::NoPen);

    painter.drawRect(
        QRectF(position.x() - 13,
               position.y() - 13,
               26, 26));

    painter.setPen(Qt::black);

    painter.drawText(
        position + QPointF(18, 5),
        "Warehouse");
}

void LiveMapWidget::drawHouses(QPainter &painter)
{
    QJsonArray orders =
        liveData["orders"].toArray();

    painter.setPen(Qt::NoPen);
    painter.setBrush(QColor("#43A047"));

    for (int i = 0; i < orders.size(); i++)
    {
        QJsonObject order =
            orders[i].toObject();

        int nodeId =
            order["deliveryNode"].toInt(-1);

        QPointF position = mapPosition(nodeId);

        if (nodeId < 0 || nodeId >= 15)
            continue;

        painter.drawEllipse(
            position, 7, 7);

        painter.setPen(Qt::black);

        painter.drawText(
            position + QPointF(9, -8),
            QString("H%1").arg(nodeId));

        painter.setPen(Qt::NoPen);
        painter.setBrush(QColor("#43A047"));
    }
}

void LiveMapWidget::drawDrivers(QPainter &painter)
{
    QJsonArray drivers =
        liveData["drivers"].toArray();

    for (int i = 0; i < drivers.size(); i++)
    {
        QJsonObject driver =
            drivers[i].toObject();

        double x = driver["x"].toDouble();
        double y = driver["y"].toDouble();

        QPointF position =
            scalePosition(QPointF(x, y));

        QString vehicle =
            driver["vehicle"].toString();

        QColor color;

        if (vehicle == "Walking")
            color = QColor("#F57C00");
        else if (vehicle == "Two Wheeler")
            color = QColor("#8E24AA");
        else
            color = QColor("#D32F2F");

        painter.setBrush(color);
        painter.setPen(Qt::white);

        painter.drawEllipse(
            position, 9, 9);

        painter.setPen(Qt::black);

        painter.drawText(
            position + QPointF(11, 5),
            QString("D%1").arg(
                driver["id"].toInt()));
    }
}
