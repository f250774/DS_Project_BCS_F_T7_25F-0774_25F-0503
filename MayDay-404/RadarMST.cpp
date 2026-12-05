#include "RadarMST.h"
#include "RadarSweep.h"
#include "Utils.h"
#include <iostream>

RadarMST::RadarMST(SpaceGraph* g)
{
    graph = g;
    chosen = nullptr;
    chosenCount = 0;
    totalCost = 0;
    components = 0;
}

RadarMST::~RadarMST()
{
    delete[] chosen;
}

// ---------- corridor heap ----------
CorridorHeap::CorridorHeap(int startCapacity)
{
    capacity = startCapacity < 4 ? 4 : startCapacity;
    items = new Corridor[capacity];
    size = 0;
}

CorridorHeap::~CorridorHeap()
{
    delete[] items;
}

void CorridorHeap::swapItems(int a, int b)
{
    Corridor t = items[a];
    items[a] = items[b];
    items[b] = t;
}

bool CorridorHeap::isEmpty() const
{
    return size == 0;
}

void CorridorHeap::insert(const Corridor& c)
{
    if (size == capacity)
    {
        // grow the array when it is full
        int newCapacity = capacity * 2;
        Corridor* bigger = new Corridor[newCapacity];
        for (int i = 0; i < size; i++)
            bigger[i] = items[i];
        delete[] items;
        items = bigger;
        capacity = newCapacity;
    }
    items[size] = c;
    int i = size;
    size++;
    // heapify up
    while (i > 0 && items[i].weight < items[(i - 1) / 2].weight)
    {
        swapItems(i, (i - 1) / 2);
        i = (i - 1) / 2;
    }
}

bool CorridorHeap::extractMin(Corridor& c)
{
    if (size == 0)
        return false;
    c = items[0];
    size--;
    items[0] = items[size];
    // heapify down
    int i = 0;
    while (true)
    {
        int l = 2 * i + 1, r = 2 * i + 2, smallest = i;
        if (l < size && items[l].weight < items[smallest].weight)
            smallest = l;
        if (r < size && items[r].weight < items[smallest].weight)
            smallest = r;
        if (smallest == i)
            break;
        swapItems(i, smallest);
        i = smallest;
    }
    return true;
}

// ---------- Prim's MST ----------

// puts every working corridor from u to a vertex outside the tree into the heap
void RadarMST::pushCorridors(int u, bool* inTree, CorridorHeap& heap) const
{
    for (EdgeNode* e = graph->getNeighbours(u); e != nullptr; e = e->next)
    {
        if (e->disabled || inTree[e->to])
            continue;
        Corridor c;
        c.from = u;
        c.to = e->to;
        c.weight = e->weight;
        heap.insert(c);
    }
}

void RadarMST::growFrom(int start, bool* inTree, CorridorHeap& heap)
{
    inTree[start] = true;
    pushCorridors(start, inTree, heap);
    Corridor c;
    while (heap.extractMin(c))
    {
        if (inTree[c.to])
            continue;   // both ends already in the tree, would make a cycle
        inTree[c.to] = true;
        chosen[chosenCount++] = c;
        totalCost += c.weight;
        pushCorridors(c.to, inTree, heap);
    }
}

void RadarMST::computeMST()
{
    int n = graph->getSectorCount();
    delete[] chosen;
    chosen = nullptr;
    chosenCount = 0;
    totalCost = 0;
    components = 0;
    if (n == 0)
        return;

    bool* inTree = new bool[n];
    for (int i = 0; i < n; i++)
        inTree[i] = false;
    chosen = new Corridor[n];
    CorridorHeap heap(graph->getCorridorCount() * 2);

    // start from the Control Tower (vertex 0), if some part is cut off
    // start again from it so we still get a spanning forest
    for (int v = 0; v < n; v++)
    {
        if (!inTree[v])
        {
            components++;
            growFrom(v, inTree, heap);
        }
    }
    delete[] inTree;
}

void RadarMST::displayMST() const
{
    cout << "\nMINIMUM RADAR COVERAGE (Prim's MST)\n";
    cout << "  Selected corridors:\n";
    for (int i = 0; i < chosenCount; i++)
    {
        cout << "  " << padRight(intToText(i + 1) + ".", 4) << padRight(graph->getName(chosen[i].from), 24)
             << " <-> " << padRight(graph->getName(chosen[i].to), 24) << chosen[i].weight << " tick(s)\n";
    }
    cout << "  Corridors used: " << chosenCount << " for " << graph->getSectorCount() << " vertices\n";
    cout << "  Total MST cost: " << totalCost << " tick(s)\n";
    if (components > 1)
        cout << "  Note: airspace is split into " << components << " parts, this is a spanning forest.\n";
}

// BFS over MST edges only, skipping one edge, counts reachable vertices from vertex 0
int RadarMST::countReachable(int skipEdge) const
{
    int n = graph->getSectorCount();
    bool* visited = new bool[n];
    for (int i = 0; i < n; i++)
        visited[i] = false;
    IntQueue queue;
    visited[0] = true;
    queue.enqueue(0);
    int reached = 0;
    while (!queue.isEmpty())
    {
        int u = queue.dequeue();
        reached++;
        for (int e = 0; e < chosenCount; e++)
        {
            if (e == skipEdge)
                continue;
            int other = -1;
            if (chosen[e].from == u)
                other = chosen[e].to;
            else if (chosen[e].to == u)
                other = chosen[e].from;
            if (other != -1 && !visited[other])
            {
                visited[other] = true;
                queue.enqueue(other);
            }
        }
    }
    delete[] visited;
    return reached;
}

// removes each MST edge one by one to show the tree breaks every time
void RadarMST::verifyConnectivity() const
{
    int n = graph->getSectorCount();
    if (n == 0)
        return;
    cout << "\n  Verifying minimality (remove one MST corridor at a time):\n";
    int full = countReachable(-1);
    cout << "  With all MST corridors: " << full << " / " << n << " vertices connected\n";
    int breaks = 0;
    for (int i = 0; i < chosenCount; i++)
    {
        int reached = countReachable(i);
        cout << "  - remove " << padRight(shortName(graph->getName(chosen[i].from)) + " <-> " +
                                          shortName(graph->getName(chosen[i].to)), 40)
             << "reached " << reached << "/" << n;
        if (reached < full)
        {
            cout << "  DISCONNECTED\n";
            breaks++;
        }
        else
            cout << "  still connected\n";
    }
    if (breaks == chosenCount)
        cout << "  Result: every MST corridor is needed, so the coverage is minimal.\n";
}
