#include "Registration.h"
#include "Utils.h"
#include <iostream>

// ---------------- hash table ----------------

FlightHashTable::FlightHashTable()
{
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        keys[i] = "";
        values[i] = nullptr;
        states[i] = EMPTY;
    }
    itemCount = 0;
    collisionCount = 0;
    longestProbe = 0;
    tombstoneCount = 0;
}

// polynomial hash: h = h*31 + char, kept inside table size
int FlightHashTable::hashFunction(const string& key) const
{
    string upper = toUpperText(key);
    int h = 0;
    for (int i = 0; i < (int)upper.length(); i++)
        h = (h * 31 + (unsigned char)upper[i]) % TABLE_SIZE;
    return h;
}

// returns the slot of the key or -1, probes tells how many slots we checked
int FlightHashTable::findSlot(const string& key, int& probes) const
{
    string upper = toUpperText(key);
    int index = hashFunction(upper);
    probes = 0;
    for (int i = 0; i < TABLE_SIZE; i++)
    {
        probes++;
        if (states[index] == EMPTY)
            return -1;
        if (states[index] == OCCUPIED && keys[index] == upper)
            return index;
        index = (index + 1) % TABLE_SIZE;
    }
    return -1;
}

bool FlightHashTable::insert(const string& callsign, Flight* flight)
{
    int probes = 0;
    if (findSlot(callsign, probes) != -1)
        return false;   // already there
    if (itemCount >= TABLE_SIZE)
        return false;   // table full

    string upper = toUpperText(callsign);
    int index = hashFunction(upper);
    int chain = 1;
    while (states[index] == OCCUPIED)
    {
        collisionCount++;
        index = (index + 1) % TABLE_SIZE;
        chain++;
    }
    if (states[index] == DELETED)
        tombstoneCount--;

    keys[index] = upper;
    values[index] = flight;
    states[index] = OCCUPIED;
    itemCount++;
    if (chain > longestProbe)
        longestProbe = chain;
    return true;
}

Flight* FlightHashTable::find(const string& callsign) const
{
    int probes = 0;
    return find(callsign, probes);
}

Flight* FlightHashTable::find(const string& callsign, int& probes) const
{
    int slot = findSlot(callsign, probes);
    if (slot == -1)
        return nullptr;
    return values[slot];
}

// we leave a tombstone so the probe chains after it still work
bool FlightHashTable::remove(const string& callsign)
{
    int probes = 0;
    int slot = findSlot(callsign, probes);
    if (slot == -1)
        return false;
    states[slot] = DELETED;
    values[slot] = nullptr;
    keys[slot] = "";
    itemCount--;
    tombstoneCount++;
    return true;
}

int FlightHashTable::size() const
{
    return itemCount;
}

void FlightHashTable::displayStats() const
{
    printBorder();
    printBoxTitle("HASH TABLE STATS (linear probing)");
    printBorder();
    printBoxLine("  Table size:           " + intToText(TABLE_SIZE) + " (prime)");
    printBoxLine("  Flights stored:       " + intToText(itemCount));
    printBoxLine("  Load factor:          " + decimalText(itemCount, TABLE_SIZE));
    printBoxLine("  Collisions so far:    " + intToText(collisionCount));
    printBoxLine("  Longest probe chain:  " + intToText(longestProbe));
    printBoxLine("  Tombstones:           " + intToText(tombstoneCount));
    printBorder();
}

// ---------------- registration ----------------

Registration::Registration()
{
    head = nullptr;
    tail = nullptr;
    flightCount = 0;
    crewHead = nullptr;
    crewTail = nullptr;
    crewCount = 0;
}

// the list owns the flights, so it deletes them here
Registration::~Registration()
{
    FlightNode* current = head;
    while (current != nullptr)
    {
        FlightNode* next = current->next;
        delete current->data;
        delete current;
        current = next;
    }
    CrewNode* crew = crewHead;
    while (crew != nullptr)
    {
        CrewNode* next = crew->next;
        delete crew;
        crew = next;
    }
}

// insert at tail and also put in the hash table
bool Registration::addFlight(Flight* flight)
{
    if (flight == nullptr)
        return false;
    flight->callsign = toUpperText(flight->callsign);
    if (!table.insert(flight->callsign, flight))
        return false;

    FlightNode* node = new FlightNode(flight);
    if (head == nullptr)
    {
        head = node;
        tail = node;
    }
    else
    {
        tail->next = node;
        tail = node;
    }
    flightCount++;
    return true;
}

bool Registration::removeFlight(const string& callsign)
{
    string upper = toUpperText(callsign);
    FlightNode* prev = nullptr;
    FlightNode* current = head;
    while (current != nullptr && current->data->callsign != upper)
    {
        prev = current;
        current = current->next;
    }
    if (current == nullptr)
        return false;

    if (prev == nullptr)
        head = current->next;
    else
        prev->next = current->next;
    if (current == tail)
        tail = prev;

    table.remove(upper);
    delete current->data;
    delete current;
    flightCount--;
    return true;
}

// runs every tick, burns 1 tick of fuel for every flight
void Registration::updateAllFlights()
{
    FlightNode* current = head;
    while (current != nullptr)
    {
        Flight* f = current->data;
        if (f->landingNow)
        {
            current = current->next;
            continue;
        }
        int before = f->fuelRemaining;
        if (f->fuelRemaining > 0)
            f->fuelRemaining--;
        cout << "  " << f->callsign << " fuel " << twoDigits(before) << " -> " << twoDigits(f->fuelRemaining);
        if (f->fuelRemaining <= 3)
            cout << "   (LOW FUEL)";
        cout << "\n";
        current = current->next;
    }
}

void Registration::displayAllFlights() const
{
    cout << "\nFLIGHT REGISTRY (linked list order) - " << flightCount << " active flight(s)\n";
    cout << padRight("Callsign", 9) << padRight("Type", 16) << padRight("Airline", 9)
         << padRight("From", 10) << padRight("To", 16) << padRight("Pax", 5) << padRight("Fuel", 5)
         << padRight("Sector", 22) << padRight("Runway", 11) << padRight("Pri", 4) << "Arr\n";
    cout << repeatChar('-', 112) << "\n";
    FlightNode* current = head;
    while (current != nullptr)
    {
        Flight* f = current->data;
        cout << padRight(f->callsign, 9) << padRight(f->aircraftType, 16) << padRight(f->airline, 9)
             << padRight(f->origin, 10) << padRight(f->destination, 16) << padRight(intToText(f->passengerCount), 5)
             << padRight(intToText(f->fuelRemaining), 5) << padRight(f->currentSector, 22)
             << padRight(shortName(f->assignedRunway), 11) << padRight(intToText(f->priorityLevel), 4)
             << f->arrivalTick << "\n";
        current = current->next;
    }
    if (head == nullptr)
        cout << "  (no active flights)\n";
}

void Registration::addCrew(const Crew& crew)
{
    CrewNode* node = new CrewNode(crew);
    if (crewHead == nullptr)
    {
        crewHead = node;
        crewTail = node;
    }
    else
    {
        crewTail->next = node;
        crewTail = node;
    }
    crewCount++;
}

void Registration::displayAllCrew() const
{
    cout << "\nCREW RECORDS - " << crewCount << " member(s)\n";
    cout << padRight("ID", 8) << padRight("Name", 26) << padRight("Role", 22) << "Callsign\n";
    cout << repeatChar('-', 66) << "\n";
    CrewNode* current = crewHead;
    while (current != nullptr)
    {
        cout << padRight(current->data.employeeID, 8) << padRight(current->data.name, 26)
             << padRight(current->data.role, 22) << current->data.assignedCallsign << "\n";
        current = current->next;
    }
}

void Registration::displayCrewOf(const string& callsign) const
{
    CrewNode* current = crewHead;
    bool any = false;
    while (current != nullptr)
    {
        if (equalsIgnoreCase(current->data.assignedCallsign, callsign))
        {
            cout << "    " << padRight(current->data.employeeID, 8) << padRight(current->data.name, 26)
                 << current->data.role << "\n";
            any = true;
        }
        current = current->next;
    }
    if (!any)
        cout << "    (no crew records)\n";
}

Flight* Registration::findFlight(const string& callsign) const
{
    return table.find(callsign);
}

Flight* Registration::findFlight(const string& callsign, int& probes) const
{
    return table.find(callsign, probes);
}

bool Registration::crewExists(const string& employeeID) const
{
    CrewNode* current = crewHead;
    while (current != nullptr)
    {
        if (equalsIgnoreCase(current->data.employeeID, employeeID))
            return true;
        current = current->next;
    }
    return false;
}

// captain first, if no captain then any pilot (but not co-pilot)
string Registration::pilotOf(const string& callsign) const
{
    string pilot = "";
    CrewNode* current = crewHead;
    while (current != nullptr)
    {
        if (equalsIgnoreCase(current->data.assignedCallsign, callsign))
        {
            if (containsText(current->data.role, "Captain"))
                return current->data.name;
            if (pilot == "" && containsText(current->data.role, "Pilot") && !containsText(current->data.role, "Co-"))
                pilot = current->data.name;
        }
        current = current->next;
    }
    return pilot;
}

// picks a random pilot whose callsign is STANDBY and gives him/her this flight
string Registration::assignStandbyPilot(const string& callsign)
{
    int count = 0;
    CrewNode* current = crewHead;
    while (current != nullptr)
    {
        if (equalsIgnoreCase(current->data.assignedCallsign, "STANDBY") &&
            (containsText(current->data.role, "Captain") || containsText(current->data.role, "Pilot")))
            count++;
        current = current->next;
    }
    if (count == 0)
        return "";

    int pick = randomBetween(0, count - 1);
    current = crewHead;
    while (current != nullptr)
    {
        if (equalsIgnoreCase(current->data.assignedCallsign, "STANDBY") &&
            (containsText(current->data.role, "Captain") || containsText(current->data.role, "Pilot")))
        {
            if (pick == 0)
            {
                current->data.assignedCallsign = callsign;
                return current->data.name;
            }
            pick--;
        }
        current = current->next;
    }
    return "";
}

void Registration::displayHashStats() const
{
    table.displayStats();
}

FlightNode* Registration::getHead() const
{
    return head;
}

int Registration::getFlightCount() const
{
    return flightCount;
}

int Registration::getCrewCount() const
{
    return crewCount;
}
