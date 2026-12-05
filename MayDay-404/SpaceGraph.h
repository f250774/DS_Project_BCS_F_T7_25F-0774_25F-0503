#ifndef SPACEGRAPH_H
#define SPACEGRAPH_H

#include <string>
using namespace std;

// node of the adjacency list
struct EdgeNode
{
    int to;
    int weight;        // travel time in ticks (1 tick = 30 seconds)
    bool disabled;     // corridor knocked out by a cyber attack
    EdgeNode* next;
};

// Module 6: airspace graph, sectors and runways are vertices, corridors are edges
class SpaceGraph
{
public:
    SpaceGraph();
    ~SpaceGraph();

    int addSector(const string& name);
    bool addCorridor(const string& from, const string& to, int weightTicks);
    int getWeight(int from, int to) const;
    int getWeight(const string& from, const string& to) const;
    void displayAdjacencyList() const;
    void displayAdjacencyMatrix() const;
    int getSectorCount() const;

    int indexOf(const string& exactName) const;
    int findSector(const string& input) const;
    string getName(int index) const;
    bool isRunway(int index) const;
    bool isRestricted(int index) const;
    EdgeNode* getNeighbours(int index) const;
    int getCorridorCount() const;

    bool disableCorridor(int a, int b);
    bool enableCorridor(int a, int b);
    void displayDisabledCorridors() const;

private:
    string* names;
    EdgeNode** adjacency;
    int** matrix;      // 0 means no usable corridor
    int count;
    int capacity;

    void grow();
    void addEdgeNode(int from, int to, int weight);
    string shortCode(int index) const;
};

#endif
