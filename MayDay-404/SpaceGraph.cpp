#include "SpaceGraph.h"
#include "Utils.h"
#include <iostream>

SpaceGraph::SpaceGraph()
{
    capacity = 8;
    count = 0;
    names = new string[capacity];
    adjacency = new EdgeNode*[capacity];
    matrix = new int*[capacity];
    for (int i = 0; i < capacity; i++)
    {
        adjacency[i] = nullptr;
        matrix[i] = new int[capacity];
        for (int j = 0; j < capacity; j++)
            matrix[i][j] = 0;
    }
}

SpaceGraph::~SpaceGraph()
{
    for (int i = 0; i < capacity; i++)
    {
        EdgeNode* e = adjacency[i];
        while (e != nullptr)
        {
            EdgeNode* next = e->next;
            delete e;
            e = next;
        }
        delete[] matrix[i];
    }
    delete[] adjacency;
    delete[] matrix;
    delete[] names;
}

// doubles the arrays and the 2D matrix when we run out of room
void SpaceGraph::grow()
{
    int newCapacity = capacity * 2;
    string* newNames = new string[newCapacity];
    EdgeNode** newAdj = new EdgeNode*[newCapacity];
    int** newMatrix = new int*[newCapacity];
    for (int i = 0; i < newCapacity; i++)
    {
        newAdj[i] = nullptr;
        newMatrix[i] = new int[newCapacity];
        for (int j = 0; j < newCapacity; j++)
            newMatrix[i][j] = 0;
    }
    for (int i = 0; i < count; i++)
    {
        newNames[i] = names[i];
        newAdj[i] = adjacency[i];
        for (int j = 0; j < count; j++)
            newMatrix[i][j] = matrix[i][j];
    }
    for (int i = 0; i < capacity; i++)
        delete[] matrix[i];
    delete[] matrix;
    delete[] adjacency;
    delete[] names;
    names = newNames;
    adjacency = newAdj;
    matrix = newMatrix;
    capacity = newCapacity;
}

// returns index of the sector, adds it if it is new
int SpaceGraph::addSector(const string& name)
{
    string clean = trimText(name);
    int existing = indexOf(clean);
    if (existing != -1)
        return existing;
    if (count == capacity)
        grow();
    names[count] = clean;
    adjacency[count] = nullptr;
    count++;
    return count - 1;
}

void SpaceGraph::addEdgeNode(int from, int to, int weight)
{
    EdgeNode* e = adjacency[from];
    while (e != nullptr)
    {
        if (e->to == to)
        {
            e->weight = weight;
            e->disabled = false;
            return;
        }
        e = e->next;
    }
    // add at the end so neighbours keep the file order
    EdgeNode* node = new EdgeNode;
    node->to = to;
    node->weight = weight;
    node->disabled = false;
    node->next = nullptr;
    if (adjacency[from] == nullptr)
    {
        adjacency[from] = node;
        return;
    }
    EdgeNode* last = adjacency[from];
    while (last->next != nullptr)
        last = last->next;
    last->next = node;
}

// corridors work both ways, so both directions go in both representations
bool SpaceGraph::addCorridor(const string& from, const string& to, int weightTicks)
{
    if (weightTicks <= 0 || trimText(from) == "" || trimText(to) == "")
        return false;
    int a = addSector(from);
    int b = addSector(to);
    if (a == b)
        return false;
    addEdgeNode(a, b, weightTicks);
    addEdgeNode(b, a, weightTicks);
    matrix[a][b] = weightTicks;
    matrix[b][a] = weightTicks;
    return true;
}

int SpaceGraph::getWeight(int from, int to) const
{
    if (from < 0 || to < 0 || from >= count || to >= count)
        return 0;
    return matrix[from][to];
}

int SpaceGraph::getWeight(const string& from, const string& to) const
{
    return getWeight(indexOf(from), indexOf(to));
}

int SpaceGraph::getSectorCount() const
{
    return count;
}

int SpaceGraph::indexOf(const string& exactName) const
{
    for (int i = 0; i < count; i++)
    {
        if (equalsIgnoreCase(names[i], exactName))
            return i;
    }
    return -1;
}

// lets the player type short names: "17", "Runway 17", "Syntax", "alpha tree"
int SpaceGraph::findSector(const string& input) const
{
    string text = trimText(input);
    if (text == "")
        return -1;
    int exact = indexOf(text);
    if (exact != -1)
        return exact;

    int number = 0;
    if (parseInt(text, number) && number >= 0)
        text = "Runway " + twoDigits(number);

    int found = -1;
    int matches = 0;
    for (int i = 0; i < count; i++)
    {
        if (startsWithIgnoreCase(names[i], text) || equalsIgnoreCase(shortName(names[i]), text))
        {
            found = i;
            matches++;
        }
    }
    if (matches == 1)
        return found;
    return -1;   // not found or more than one match
}

string SpaceGraph::getName(int index) const
{
    if (index < 0 || index >= count)
        return "?";
    return names[index];
}

bool SpaceGraph::isRunway(int index) const
{
    if (index < 0 || index >= count)
        return false;
    return startsWithIgnoreCase(names[index], "Runway");
}

bool SpaceGraph::isRestricted(int index) const
{
    if (index < 0 || index >= count)
        return false;
    return containsText(names[index], "Restricted");
}

EdgeNode* SpaceGraph::getNeighbours(int index) const
{
    if (index < 0 || index >= count)
        return nullptr;
    return adjacency[index];
}

int SpaceGraph::getCorridorCount() const
{
    int total = 0;
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++)
            if (matrix[i][j] > 0)
                total++;
    return total;
}

bool SpaceGraph::disableCorridor(int a, int b)
{
    if (getWeight(a, b) <= 0)
        return false;
    matrix[a][b] = 0;
    matrix[b][a] = 0;
    for (EdgeNode* e = adjacency[a]; e != nullptr; e = e->next)
        if (e->to == b)
            e->disabled = true;
    for (EdgeNode* e = adjacency[b]; e != nullptr; e = e->next)
        if (e->to == a)
            e->disabled = true;
    return true;
}

bool SpaceGraph::enableCorridor(int a, int b)
{
    bool done = false;
    for (EdgeNode* e = adjacency[a]; e != nullptr; e = e->next)
    {
        if (e->to == b && e->disabled)
        {
            e->disabled = false;
            matrix[a][b] = e->weight;
            matrix[b][a] = e->weight;
            done = true;
        }
    }
    for (EdgeNode* e = adjacency[b]; e != nullptr; e = e->next)
        if (e->to == a)
            e->disabled = false;
    return done;
}

// short code for the matrix columns, e.g. "Control Tower" -> CT, "Runway 12 (West)" -> R12
string SpaceGraph::shortCode(int index) const
{
    string name = shortName(names[index]);
    if (isRunway(index))
        return "R" + trimText(name.substr(6));
    string code = "";
    bool newWord = true;
    for (int i = 0; i < (int)name.length(); i++)
    {
        if (name[i] == ' ')
            newWord = true;
        else if (newWord)
        {
            code += name[i];
            newWord = false;
        }
    }
    return toUpperText(code);
}

void SpaceGraph::displayAdjacencyList() const
{
    cout << "\nAIRSPACE NETWORK - ADJACENCY LIST (" << count << " vertices, "
         << getCorridorCount() << " active corridors)\n";
    for (int i = 0; i < count; i++)
    {
        cout << "  " << padRight(names[i], 24) << ": ";
        EdgeNode* e = adjacency[i];
        if (e == nullptr)
            cout << "(no corridors)";
        while (e != nullptr)
        {
            cout << shortName(names[e->to]) << "(" << e->weight << ")";
            if (e->disabled)
                cout << "[DISABLED]";
            if (e->next != nullptr)
                cout << " -> ";
            e = e->next;
        }
        cout << "\n";
    }
}

void SpaceGraph::displayAdjacencyMatrix() const
{
    cout << "\nADJACENCY MATRIX (weights in ticks, 0 = no corridor)\n";
    cout << "      ";
    for (int j = 0; j < count; j++)
        cout << padRight(shortCode(j), 5);
    cout << "\n";
    for (int i = 0; i < count; i++)
    {
        cout << "  " << padRight(shortCode(i), 4);
        for (int j = 0; j < count; j++)
            cout << padRight(intToText(matrix[i][j]), 5);
        cout << "\n";
    }
    cout << "  Codes: ";
    for (int i = 0; i < count; i++)
    {
        cout << shortCode(i) << "=" << shortName(names[i]);
        if (i < count - 1)
            cout << ", ";
        if (i % 4 == 3)
            cout << "\n         ";
    }
    cout << "\n";
}

void SpaceGraph::displayDisabledCorridors() const
{
    bool any = false;
    for (int i = 0; i < count; i++)
    {
        for (EdgeNode* e = adjacency[i]; e != nullptr; e = e->next)
        {
            if (e->disabled && i < e->to)
            {
                if (!any)
                    cout << "\nDisabled corridors (cyber damage):\n";
                cout << "  " << names[i] << " <-> " << names[e->to] << "\n";
                any = true;
            }
        }
    }
    if (!any)
        cout << "\nNo corridors are disabled.\n";
}
