
#include "pathfinder.h"

#include <limits>

PathResult PathFinder::findShortestPath(
    const Town &town,
    int startNode,
    int endNode,
    const Driver &driver) const
{
    PathResult result;
    result.totalTime = 0.0;
    result.found = false;

    int nodeCount = town.nodes.size();

    if (startNode < 0 || endNode < 0 ||
        startNode >= nodeCount || endNode >= nodeCount)
        return result;

    if (startNode == endNode)
    {
        result.path.append(startNode);
        result.found = true;
        return result;
    }

    QVector<double> distance(
        nodeCount, std::numeric_limits<double>::max());

    QVector<int> previous(nodeCount, -1);
    QVector<bool> visited(nodeCount, false);

    distance[startNode] = 0.0;

    for (int i = 0; i < nodeCount; i++)
    {
        int current = -1;
        double minimum = std::numeric_limits<double>::max();

        for (int j = 0; j < nodeCount; j++)
        {
            if (!visited[j] && distance[j] < minimum)
            {
                minimum = distance[j];
                current = j;
            }
        }

        if (current == -1)
            break;

        if (current == endNode)
            break;

        visited[current] = true;

        for (const RoadEdge &road : town.roads)
        {
            if (road.isBlocked)
                continue;

            int next = -1;

            // Roads are treated as bidirectional.
            if (road.fromNode == current)
                next = road.toNode;
            else if (road.toNode == current)
                next = road.fromNode;
            else
                continue;

            if (next < 0 || next >= nodeCount || visited[next])
                continue;

            if (road.type == RoadType::Highway &&
                !driver.canUseHighway)
                continue;

            double speed = driver.streetSpeed;

            if (road.type == RoadType::Highway)
                speed = driver.highwaySpeed;

            if (speed <= 0.0)
                continue;

            double travelTime = road.distance / speed;
            double newDistance = distance[current] + travelTime;

            if (newDistance < distance[next])
            {
                distance[next] = newDistance;
                previous[next] = current;
            }
        }
    }

    if (distance[endNode] ==
        std::numeric_limits<double>::max())
        return result;

    int node = endNode;

    while (node != -1)
    {
        result.path.prepend(node);
        node = previous[node];
    }

    result.totalTime = distance[endNode];
    result.found = true;

    return result;
}
