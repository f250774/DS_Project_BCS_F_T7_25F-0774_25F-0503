#ifndef RADARSWEEP_H
#define RADARSWEEP_H

#include "SpaceGraph.h"

// small linked queue of vertex numbers for BFS
class IntQueue
{
public:
    IntQueue();
    ~IntQueue();
    void enqueue(int value);
    int dequeue();
    bool isEmpty() const;
private:
    struct Node { int value; Node* next; };
    Node* front;
    Node* rear;
};

// small linked stack of vertex numbers for DFS
class IntStack
{
public:
    IntStack();
    ~IntStack();
    void push(int value);
    int pop();
    bool isEmpty() const;
private:
    struct Node { int value; Node* next; };
    Node* top;
};

// Module 7: BFS / DFS over the airspace
class RadarSweep
{
public:
    RadarSweep(SpaceGraph* graph);

    int bfsFrom(int source);
    void sectorsWithinHops(int source, int hops);
    void dfsFrom(int source);
    bool isReachable(int from, int to);
    bool searchMissingFlight(const string& lastKnownSector);

private:
    SpaceGraph* graph;
    void bfsParents(int source, int* parent, int* level, bool* visited);
};

#endif
