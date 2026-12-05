#include "RouteFinder.h"
#include "Utils.h"
#include <iostream>

const int INFINITE_COST = 1000000;

// ---------- distance heap ----------
DistanceHeap::DistanceHeap(int startCapacity)
{
    capacity = startCapacity < 4 ? 4 : startCapacity;
    vertices = new int[capacity];
    distances = new int[capacity];
    size = 0;
}

DistanceHeap::~DistanceHeap()
{
    delete[] vertices;
    delete[] distances;
}

void DistanceHeap::swapItems(int a, int b)
{
    int tv = vertices[a];
    int td = distances[a];
    vertices[a] = vertices[b];
    distances[a] = distances[b];
    vertices[b] = tv;
    distances[b] = td;
}

void DistanceHeap::insert(int vertex, int distance)
{
    if (size == capacity)
    {
        int newCapacity = capacity * 2;
        int* nv = new int[newCapacity];
        int* nd = new int[newCapacity];
        for (int i = 0; i < size; i++)
        {
            nv[i] = vertices[i];
            nd[i] = distances[i];
        }
        delete[] vertices;
        delete[] distances;
        vertices = nv;
        distances = nd;
        capacity = newCapacity;
    }
    vertices[size] = vertex;
    distances[size] = distance;
    int i = size;
    size++;
    while (i > 0 && distances[i] < distances[(i - 1) / 2])
    {
        swapItems(i, (i - 1) / 2);
        i = (i - 1) / 2;
    }
}

bool DistanceHeap::extractMin(int& vertex, int& distance)
{
    if (size == 0)
        return false;
    vertex = vertices[0];
    distance = distances[0];
    size--;
    vertices[0] = vertices[size];
    distances[0] = distances[size];
    int i = 0;
    while (true)
    {
        int l = 2 * i + 1, r = 2 * i + 2, smallest = i;
        if (l < size && distances[l] < distances[smallest])
            smallest = l;
        if (r < size && distances[r] < distances[smallest])
            smallest = r;
        if (smallest == i)
            break;
        swapItems(i, smallest);
        i = smallest;
    }
    return true;
}

bool DistanceHeap::isEmpty() const
{
    return size == 0;
}

// ---------- route finder ----------
RouteFinder::RouteFinder(SpaceGraph* g)
{
    graph = g;
    lastParent = nullptr;
    lastParentSize = 0;
}

// standard Dijkstra, edge weights come from the adjacency matrix
void RouteFinder::dijkstra(int source, int* distance, int* parent)
{
    int n = graph->getSectorCount();
    bool* done = new bool[n];
    for (int i = 0; i < n; i++)
    {
        distance[i] = INFINITE_COST;
        parent[i] = -1;
        done[i] = false;
    }
    distance[source] = 0;
    DistanceHeap heap(n);
    heap.insert(source, 0);

    int u, d;
    while (heap.extractMin(u, d))
    {
        if (done[u])
            continue;     // old entry, already finished
        done[u] = true;
        // runways are end points, planes do not fly through a runway
        if (u != source && graph->isRunway(u))
            continue;
        for (int v = 0; v < n; v++)
        {
            int w = graph->getWeight(u, v);
            if (w > 0 && !done[v] && distance[u] + w < distance[v])
            {
                distance[v] = distance[u] + w;
                parent[v] = u;
                heap.insert(v, distance[v]);
            }
        }
    }
    delete[] done;
}

// follows the parent pointers back from destination to source
Route RouteFinder::buildRoute(int source, int destination, const int* distance, const int* parent)
{
    Route route;
    route.length = 0;
    route.totalCost = 0;
    route.found = false;
    if (destination < 0 || distance[destination] >= INFINITE_COST)
        return route;

    int reversed[MAX_ROUTE_NODES];
    int count = 0;
    for (int v = destination; v != -1 && count < MAX_ROUTE_NODES; v = parent[v])
        reversed[count++] = v;
    if (reversed[count - 1] != source)
        return route;
    for (int i = 0; i < count; i++)
        route.nodes[i] = reversed[count - 1 - i];
    route.length = count;
    route.totalCost = distance[destination];
    route.found = true;
    return route;
}

Route RouteFinder::findFastestRoute(int sourceSector, int destinationRunway)
{
    Route empty;
    empty.length = 0;
    empty.totalCost = 0;
    empty.found = false;
    int n = graph->getSectorCount();
    if (sourceSector < 0 || destinationRunway < 0 || sourceSector >= n || destinationRunway >= n)
        return empty;

    int* distance = new int[n];
    int* parent = new int[n];
    dijkstra(sourceSector, distance, parent);
    Route route = buildRoute(sourceSector, destinationRunway, distance, parent);
    delete[] distance;
    delete[] parent;
    return route;
}

// closest runway out of the allowed ones (allowed == nullptr means any runway)
Route RouteFinder::findNearestRunway(int sourceSector, const bool* allowedRunways)
{
    Route empty;
    empty.length = 0;
    empty.totalCost = 0;
    empty.found = false;
    int n = graph->getSectorCount();
    if (sourceSector < 0 || sourceSector >= n)
        return empty;

    int* distance = new int[n];
    int* parent = new int[n];
    dijkstra(sourceSector, distance, parent);
    int best = -1;
    for (int i = 0; i < n; i++)
    {
        if (!graph->isRunway(i))
            continue;
        if (allowedRunways != nullptr && !allowedRunways[i])
            continue;
        if (distance[i] < INFINITE_COST && (best == -1 || distance[i] < distance[best]))
            best = i;
    }
    Route route = empty;
    if (best != -1)
        route = buildRoute(sourceSector, best, distance, parent);
    delete[] distance;
    delete[] parent;
    return route;
}

void RouteFinder::printRoute(const Route& route) const
{
    if (!route.found)
    {
        cout << "  No route found.\n";
        return;
    }
    cout << "  Route: ";
    for (int i = 0; i < route.length; i++)
    {
        cout << graph->getName(route.nodes[i]);
        if (i < route.length - 1)
            cout << " -> ";
    }
    cout << "\n  Parent trace: ";
    for (int i = route.length - 1; i >= 0; i--)
    {
        cout << shortName(graph->getName(route.nodes[i]));
        if (i > 0)
            cout << " <- ";
    }
    cout << "\n  Legs: ";
    for (int i = 0; i < route.length - 1; i++)
    {
        cout << graph->getWeight(route.nodes[i], route.nodes[i + 1]);
        if (i < route.length - 2)
            cout << " + ";
    }
    cout << "\n  Total travel time: " << route.totalCost << " tick(s) = " << route.totalCost * 30
         << " seconds, " << (route.length - 1) << " hop(s)\n";
}
