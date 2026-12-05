#ifndef RADARMST_H
#define RADARMST_H

#include "SpaceGraph.h"

struct Corridor
{
    int from;
    int to;
    int weight;
};

// array based min-heap of corridors, smallest weight on top (used by Prim's)
class CorridorHeap
{
public:
    CorridorHeap(int startCapacity);
    ~CorridorHeap();
    void insert(const Corridor& c);
    bool extractMin(Corridor& c);
    bool isEmpty() const;
private:
    Corridor* items;
    int size;
    int capacity;
    void swapItems(int a, int b);
};

// Module 9: minimum radar coverage with Prim's algorithm
class RadarMST
{
public:
    RadarMST(SpaceGraph* graph);
    ~RadarMST();

    void computeMST();
    void displayMST() const;
    void verifyConnectivity() const;

private:
    SpaceGraph* graph;
    Corridor* chosen;
    int chosenCount;
    int totalCost;
    int components;

    // grows the tree from one start vertex
    void growFrom(int start, bool* inTree, CorridorHeap& heap);
    void pushCorridors(int u, bool* inTree, CorridorHeap& heap) const;
    int countReachable(int skipEdge) const;
};

#endif
