#ifndef REGISTRATION_H
#define REGISTRATION_H

#include "Flight.h"

// node of the singly linked flight list
struct FlightNode
{
    Flight* data;
    FlightNode* next;
    FlightNode(Flight* f) { data = f; next = nullptr; }
};

struct CrewNode
{
    Crew data;
    CrewNode* next;
    CrewNode(const Crew& c) { data = c; next = nullptr; }
};

// hash table with linear probing, key = callsign
class FlightHashTable
{
public:
    static const int TABLE_SIZE = 101;   // prime number

    FlightHashTable();
    bool insert(const string& callsign, Flight* flight);
    Flight* find(const string& callsign) const;
    Flight* find(const string& callsign, int& probes) const;
    bool remove(const string& callsign);
    void displayStats() const;
    int size() const;

private:
    // slot states, DELETED is the tombstone
    static const int EMPTY = 0;
    static const int OCCUPIED = 1;
    static const int DELETED = 2;

    string keys[TABLE_SIZE];
    Flight* values[TABLE_SIZE];
    int states[TABLE_SIZE];
    int itemCount;
    int collisionCount;
    int longestProbe;
    int tombstoneCount;

    int hashFunction(const string& key) const;
    int findSlot(const string& key, int& probes) const;
};

// Module 1: Aircraft and Crew Registry
class Registration
{
public:
    Registration();
    ~Registration();

    bool addFlight(Flight* flight);
    bool removeFlight(const string& callsign);
    void updateAllFlights();
    void displayAllFlights() const;
    void addCrew(const Crew& crew);
    void displayAllCrew() const;

    Flight* findFlight(const string& callsign) const;
    Flight* findFlight(const string& callsign, int& probes) const;
    bool crewExists(const string& employeeID) const;
    string pilotOf(const string& callsign) const;
    string assignStandbyPilot(const string& callsign);
    void displayCrewOf(const string& callsign) const;
    void displayHashStats() const;

    FlightNode* getHead() const;
    int getFlightCount() const;
    int getCrewCount() const;

private:
    FlightNode* head;
    FlightNode* tail;
    int flightCount;
    CrewNode* crewHead;
    CrewNode* crewTail;
    int crewCount;
    FlightHashTable table;
};

#endif
