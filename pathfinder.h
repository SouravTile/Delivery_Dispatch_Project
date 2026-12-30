
#ifndef PATHFINDER_H
#define PATHFINDER_H

#include "town.h"
#include "driver.h"

struct PathResult
{
    QVector<int> path;
    double totalTime;
    bool found;
};

class PathFinder
{
public:
    PathResult findShortestPath(
        const Town &town,
        int startNode,
        int endNode,
        const Driver &driver
    ) const;
};

#endif
