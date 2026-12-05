#include "RadarSweep.h"
#include "Utils.h"
#include <iostream>

// ---------- queue ----------
IntQueue::IntQueue() { front = nullptr; rear = nullptr; }

IntQueue::~IntQueue()
{
    while (!isEmpty())
        dequeue();
}

void IntQueue::enqueue(int value)
{
    Node* node = new Node;
    node->value = value;
    node->next = nullptr;
    if (rear == nullptr)
        front = rear = node;
    else
    {
        rear->next = node;
        rear = node;
    }
}

int IntQueue::dequeue()
{
    if (front == nullptr)
        return -1;
    Node* old = front;
    int value = old->value;
    front = front->next;
    if (front == nullptr)
        rear = nullptr;
    delete old;
    return value;
}

bool IntQueue::isEmpty() const { return front == nullptr; }

// ---------- stack ----------
IntStack::IntStack() { top = nullptr; }

IntStack::~IntStack()
{
    while (!isEmpty())
        pop();
}

void IntStack::push(int value)
{
    Node* node = new Node;
    node->value = value;
    node->next = top;
    top = node;
}

int IntStack::pop()
{
    if (top == nullptr)
        return -1;
    Node* old = top;
    int value = old->value;
    top = top->next;
    delete old;
    return value;
}

bool IntStack::isEmpty() const { return top == nullptr; }

// ---------- radar sweep ----------
RadarSweep::RadarSweep(SpaceGraph* g)
{
    graph = g;
}

// plain BFS that fills parent and level arrays (disabled corridors are skipped)
void RadarSweep::bfsParents(int source, int* parent, int* level, bool* visited)
{
    int n = graph->getSectorCount();
    for (int i = 0; i < n; i++)
    {
        parent[i] = -1;
        level[i] = -1;
        visited[i] = false;
    }
    IntQueue queue;
    visited[source] = true;
    level[source] = 0;
    queue.enqueue(source);
    while (!queue.isEmpty())
    {
        int u = queue.dequeue();
        for (EdgeNode* e = graph->getNeighbours(u); e != nullptr; e = e->next)
        {
            if (e->disabled || visited[e->to])
                continue;
            visited[e->to] = true;
            parent[e->to] = u;
            level[e->to] = level[u] + 1;
            queue.enqueue(e->to);
        }
    }
}

// prints the sweep level by level and returns how many vertices were reached
int RadarSweep::bfsFrom(int source)
{
    int n = graph->getSectorCount();
    if (source < 0 || source >= n)
        return 0;

    bool* visited = new bool[n];
    int* level = new int[n];
    for (int i = 0; i < n; i++)
    {
        visited[i] = false;
        level[i] = -1;
    }

    cout << "\nBFS RADAR SWEEP from " << graph->getName(source) << "\n";
    cout << "  Traversal order: ";
    IntQueue queue;
    visited[source] = true;
    level[source] = 0;
    queue.enqueue(source);
    int visitedCount = 0;
    int maxLevel = 0;
    while (!queue.isEmpty())
    {
        int u = queue.dequeue();
        if (visitedCount > 0)
            cout << " -> ";
        cout << shortName(graph->getName(u));
        visitedCount++;
        for (EdgeNode* e = graph->getNeighbours(u); e != nullptr; e = e->next)
        {
            if (!e->disabled && !visited[e->to])
            {
                visited[e->to] = true;
                level[e->to] = level[u] + 1;
                if (level[e->to] > maxLevel)
                    maxLevel = level[e->to];
                queue.enqueue(e->to);
            }
        }
    }
    cout << "\n";

    for (int l = 0; l <= maxLevel; l++)
    {
        cout << "  Level " << l << ": ";
        bool first = true;
        for (int i = 0; i < n; i++)
        {
            if (level[i] == l)
            {
                if (!first)
                    cout << ", ";
                cout << graph->getName(i);
                first = false;
            }
        }
        cout << "\n";
    }
    if (visitedCount < n)
    {
        cout << "  Not reached: ";
        for (int i = 0; i < n; i++)
            if (!visited[i])
                cout << graph->getName(i) << "  ";
        cout << "\n";
    }
    cout << "  Vertices visited: " << visitedCount << " / " << n << "\n";

    delete[] visited;
    delete[] level;
    return visitedCount;
}

void RadarSweep::sectorsWithinHops(int source, int hops)
{
    int n = graph->getSectorCount();
    if (source < 0 || source >= n)
        return;
    int* parent = new int[n];
    int* level = new int[n];
    bool* visited = new bool[n];
    bfsParents(source, parent, level, visited);
    cout << "  Within " << hops << " hops of " << graph->getName(source) << ": ";
    bool first = true;
    for (int i = 0; i < n; i++)
    {
        if (i != source && level[i] != -1 && level[i] <= hops)
        {
            if (!first)
                cout << ", ";
            cout << shortName(graph->getName(i)) << "(" << level[i] << ")";
            first = false;
        }
    }
    if (first)
        cout << "none";
    cout << "\n";
    delete[] parent;
    delete[] level;
    delete[] visited;
}

// iterative DFS with our own stack
void RadarSweep::dfsFrom(int source)
{
    int n = graph->getSectorCount();
    if (source < 0 || source >= n)
        return;
    bool* visited = new bool[n];
    int* temp = new int[n];
    for (int i = 0; i < n; i++)
        visited[i] = false;

    cout << "\nDFS SECTOR TRAVERSAL from " << graph->getName(source) << "\n  Order: ";
    IntStack stack;
    stack.push(source);
    int printed = 0;
    while (!stack.isEmpty())
    {
        int u = stack.pop();
        if (visited[u])
            continue;
        visited[u] = true;
        if (printed > 0)
            cout << " -> ";
        cout << shortName(graph->getName(u));
        printed++;

        // push neighbours backwards so the first neighbour is visited first
        int k = 0;
        for (EdgeNode* e = graph->getNeighbours(u); e != nullptr; e = e->next)
            if (!e->disabled && !visited[e->to])
                temp[k++] = e->to;
        for (int i = k - 1; i >= 0; i--)
            stack.push(temp[i]);
    }
    cout << "\n  Vertices visited: " << printed << " / " << n << "\n";
    delete[] visited;
    delete[] temp;
}

bool RadarSweep::isReachable(int from, int to)
{
    int n = graph->getSectorCount();
    if (from < 0 || to < 0 || from >= n || to >= n)
        return false;
    bool* visited = new bool[n];
    for (int i = 0; i < n; i++)
        visited[i] = false;
    IntStack stack;
    stack.push(from);
    bool found = false;
    while (!stack.isEmpty() && !found)
    {
        int u = stack.pop();
        if (visited[u])
            continue;
        visited[u] = true;
        if (u == to)
            found = true;
        for (EdgeNode* e = graph->getNeighbours(u); e != nullptr; e = e->next)
            if (!e->disabled && !visited[e->to])
                stack.push(e->to);
    }
    delete[] visited;
    return found;
}

// BFS from the Control Tower to the last known sector of the missing flight
bool RadarSweep::searchMissingFlight(const string& lastKnownSector)
{
    int tower = graph->indexOf("Control Tower");
    int target = graph->findSector(lastKnownSector);
    if (tower == -1 || target == -1)
        return false;

    int n = graph->getSectorCount();
    int* parent = new int[n];
    int* level = new int[n];
    bool* visited = new bool[n];
    bfsParents(tower, parent, level, visited);

    cout << "Running BFS from Control Tower...\n";
    bool found = visited[target];
    if (found)
    {
        // walk the parents back from the target, then print forwards
        int* path = new int[n];
        int length = 0;
        for (int v = target; v != -1; v = parent[v])
            path[length++] = v;
        cout << "Path: ";
        for (int i = length - 1; i >= 0; i--)
        {
            cout << graph->getName(path[i]);
            if (i > 0)
                cout << " -> ";
        }
        cout << "\n";
        delete[] path;
    }
    else
    {
        cout << "No radar path from Control Tower to " << graph->getName(target) << ".\n";
    }
    delete[] parent;
    delete[] level;
    delete[] visited;
    return found;
}
