#ifndef LIVEMAPWIDGET_H
#define LIVEMAPWIDGET_H

#include <QWidget>
#include <QJsonObject>

class QPainter;

class LiveMapWidget : public QWidget
{
    Q_OBJECT

public:
    explicit LiveMapWidget(QWidget *parent = nullptr);

    void updateMap(const QJsonObject &data);

protected:
    void paintEvent(QPaintEvent *event) override;

private:
    QJsonObject liveData;

    QPointF mapPosition(int nodeId) const;
    QPointF scalePosition(const QPointF &position) const;

    void drawRoads(QPainter &painter);
    void drawWarehouse(QPainter &painter);
    void drawHouses(QPainter &painter);
    void drawDrivers(QPainter &painter);
};

#endif
