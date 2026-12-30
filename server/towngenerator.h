
#ifndef TOWNGENERATOR_H
#define TOWNGENERATOR_H

#include "town.h"

class TownGenerator
{
public:
    Town generateTown();

private:
    void generateRoadNetwork(Town &town);

    void generateBuildings(Town &town);

    void generateWarehouse(Town &town);

    void generateDeliveryHouses(Town &town);

    int addNode(Town &town,
                const QPointF &position);

    void addRoad(Town &town,
                 int from,
                 int to,
                 RoadType type);

    int findNearestStreetNode(
        const Town &town,
        const QPointF &position) const;
};

#endif
