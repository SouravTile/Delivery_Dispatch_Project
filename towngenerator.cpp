#include "towngenerator.h"

#include <QRandomGenerator>
#include <QLineF>
#include <QtMath>

Town TownGenerator::generateTown()
{
    Town town;

    generateRoadNetwork(town);
    generateBuildings(town);
    generateWarehouse(town);
    generateDeliveryHouses(town);

    return town;
}

// Create road junction
int TownGenerator::addNode(
    Town &town,
    const QPointF &position)
{
    RoadNode node;

    node.id = town.nodes.size();
    node.position = position;

    town.nodes.append(node);

    return node.id;
}

// Connect two junctions
void TownGenerator::addRoad(Town &town, int from, int to, RoadType type)
{
    if (from == to)
        return;

    RoadEdge road;

    road.fromNode = from;
    road.toNode = to;

    QPointF p1 = town.nodes[from].position;
    QPointF p2 = town.nodes[to].position;

    road.distance = QLineF(p1, p2).length();

    road.type = type;
    road.isBlocked = false;

    town.roads.append(road);
}

// Find nearest road junction
int TownGenerator::findNearestStreetNode(const Town &town, const QPointF &position) const
{
    int nearest = -1;

    double minimumDistance = 1e9;

    for (const RoadNode &node : town.nodes)
    {
        double distance = QLineF(position, node.position).length();

        if (distance < minimumDistance)
        {
            minimumDistance = distance;
            nearest = node.id;
        }
    }

    return nearest;
}

// Generate connected road network
void TownGenerator::generateRoadNetwork(Town &town)
{
    const int columns = 5;
    const int rows = 3;

    const int xPositions[columns] =
        {100, 275, 450, 625, 800};

    const int yPositions[rows] =
        {130, 260, 390};

    int grid[rows][columns];

    // Create street junctions
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < columns; c++)
        {
            grid[r][c] = addNode(
                town,
                QPointF(
                    xPositions[c],
                    yPositions[r]));
        }
    }

    // Horizontal streets
    for (int r = 0; r < rows; r++)
    {
        for (int c = 0; c < columns - 1; c++)
        {
            addRoad(
                town,
                grid[r][c],
                grid[r][c + 1],
                RoadType::Street);
        }
    }

    // Vertical streets
    for (int c = 0; c < columns; c++)
    {
        for (int r = 0; r < rows - 1; r++)
        {
            addRoad(town, grid[r][c], grid[r + 1][c], RoadType::Street);
        }
    }

    // Generate highway junctions
    int highwayNodes[columns];

    for (int c = 0; c < columns; c++)
    {
        highwayNodes[c] = addNode(town, QPointF(xPositions[c], 65));
    }

    // Connect highway junctions
    for (int c = 0; c < columns - 1; c++)
    {
        addRoad(town, highwayNodes[c], highwayNodes[c + 1], RoadType::Highway);
    }

    // Connect highway to street network
    for (int c = 0; c < columns; c++)
    {
        addRoad(town, highwayNodes[c], grid[0][c], RoadType::Street);
    }
}

// Generate warehouse
void TownGenerator::generateWarehouse(Town &town)
{
    QPointF position(450, 260);

    int nodeId = findNearestStreetNode(town, position);

    // Warehouse uses an existing road junction
    town.warehouse.nodeId = nodeId;

    town.warehouse.position = town.nodes[nodeId].position;
}

// Generate delivery houses

void TownGenerator::generateDeliveryHouses(Town &town)
{
    // First 15 nodes represent the street grid:
    // 5 columns x 3 rows.
    QVector<int> availableNodes;

    for (int i = 0; i < 15; i++)
    {
        // Do not place a house at warehouse
        if (i != town.warehouse.nodeId)
        {
            availableNodes.append(i);
        }
    }

    // Generate 6 to 8 houses
    int count =
        QRandomGenerator::global()->bounded(6, 9);

    for (int i = 0; i < count; i++)
    {
        if (availableNodes.isEmpty())
            break;

        // Select a random unique road junction
        int randomIndex =
            QRandomGenerator::global()->bounded(
                availableNodes.size());

        int nodeId =
            availableNodes.takeAt(randomIndex);

        DeliveryHouse house;

        house.id = i + 1;

        // House uses existing road node
        house.nodeId = nodeId;

        house.position =
            town.nodes[nodeId].position;

        house.hasOrder = true;

        town.houses.append(house);
    }
}


// Generate buildings

void TownGenerator::generateBuildings(Town &town)
{
    const int buildingsPerBlock = 3;

    // Street positions
    const int xPositions[] =
        {100, 275, 450, 625, 800};

    const int yPositions[] =
        {130, 260, 390};

    for (int row = 0; row < 2; row++)
    {
        for (int col = 0; col < 4; col++)
        {
            int left = xPositions[col] + 18;
            int right = xPositions[col + 1] - 18;

            int top = yPositions[row] + 18;
            int bottom = yPositions[row + 1] - 18;

            for (int i = 0; i < buildingsPerBlock; i++)
            {
                int width =
                    QRandomGenerator::global()->bounded(30, 46);

                int height =
                    QRandomGenerator::global()->bounded(25, 36);

                int x =
                    QRandomGenerator::global()->bounded(
                        left, right - width + 1);

                int y =
                    QRandomGenerator::global()->bounded(
                        top, bottom - height + 1);

                Building building;

                building.rect = QRectF(
                    x, y, width, height);

                town.buildings.append(building);
            }
        }
    }
}

