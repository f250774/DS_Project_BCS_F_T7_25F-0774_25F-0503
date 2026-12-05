#ifndef FLIGHT_H
#define FLIGHT_H

#include <string>
using namespace std;

const int MAX_ROUTE = 64;

// priority levels from Table 7 (smaller number = more urgent)
const int PRIORITY_WAR = 1;
const int PRIORITY_HIJACK = 2;
const int PRIORITY_CYBER = 3;
const int PRIORITY_MISSING = 4;
const int PRIORITY_FUEL = 5;
const int PRIORITY_MEDICAL = 6;
const int PRIORITY_WEATHER = 7;
const int PRIORITY_MECHANICAL = 8;
const int PRIORITY_NORMAL = 9;

// one flight record. the Registration linked list owns these objects
struct Flight
{
    // fields asked in Module 1
    string callsign;
    string aircraftType;
    string airline;
    string origin;
    string destination;
    int passengerCount;
    int fuelRemaining;      // in ticks
    string currentSector;
    string assignedRunway;
    int arrivalTick;
    int priorityLevel;

    // extra things the game loop needs
    string pilotName;
    bool cleared;           // cleared for landing by CRO
    bool hostile;           // NullAir military aircraft
    int emergencyType;      // 0 = none, otherwise same numbers as priority
    bool emergencyActive;
    int emergencyStartTick;
    int emergencyWindow;
    string threatActor;
    int normalSinceTick;    // when it last joined normal flow

    // route the flight is following (graph vertex indexes)
    int route[MAX_ROUTE];
    int routeLength;
    int routePos;
    int edgeProgress;       // ticks spent on the current corridor

    bool inQueue;
    bool inHeap;
    bool landingNow;        // touches down this tick, so no fuel is burned

    Flight();
};

struct Crew
{
    string employeeID;
    string name;
    string role;
    string assignedCallsign;
};

string priorityName(int level);
string priorityLabel(int level);
int defaultEscalationWindow(int level);

#endif
