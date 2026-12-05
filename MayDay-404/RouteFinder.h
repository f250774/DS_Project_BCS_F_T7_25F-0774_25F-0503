#ifndef ROUTEFINDER_H
#define ROUTEFINDER_H

#include "SpaceGraph.h"

const int MAX_ROUTE_NODES = 64;

struct Route
{
    int nodes[MAX_ROUTE_NODES];
    int length;
    int totalCost;     // ticks
    bool found;
};

// min-heap keyed by distance so far (used inside Dijkstra)
class DistanceHeap
{
public:
    DistanceHeap(int startCapacity);
    ~DistanceHeap();
    void insert(int vertex, int distance);
    bool extractMin(int& vertex, int& distance);
    bool isEmpty() const;
private:
    int* vertices;
    int* distances;
    int size;
    int capacity;
    void swapItems(int a, int b);
};

// Module 8: fastest route with Dijkstra
class RouteFinder
{
public:
    RouteFinder(SpaceGraph* graph);

    Route findFastestRoute(int sourceSector, int destinationRunway);
    Route findNearestRunway(int sourceSector, const bool* allowedRunways);
    void printRoute(const Route& route) const;

private:
    SpaceGraph* graph;
    int* lastParent;
    int lastParentSize;

    void dijkstra(int source, int* distance, int* parent);
    Route buildRoute(int source, int destination, const int* distance, const int* parent);
};

#endif
