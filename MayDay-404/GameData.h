#ifndef GAMEDATA_H
#define GAMEDATA_H

#include <string>
using namespace std;

// values read from rules.txt (defaults are used if the file is missing or broken)
struct GameRules
{
    int maxTicks;
    int startingCredibility;
    int maxCredibility;
    int actionsPerTurn;
    int wrongCommandPenalty;
    int failedHijackPenalty;
    int failedCyberPenalty;
    int nonEmergencyRunwayPenalty;
    int crashPenalty;
    int medicalCasualtyPenalty;
    int hijackCounterGain;
    int cyberCounterGain;
    int warCounterGain;
    int missingFoundGain;
    int safeLandingGain;
    string emergencyRunways;
    string winCondition;
    string loseCondition;

    void setDefaults();
};

// one line of scenario.txt
struct ScenarioEvent
{
    int tick;
    string eventType;
    string target;
    ScenarioEvent* next;
};

// Table 6 row (missing.txt)
struct MissingProfile
{
    string flightName;
    string lastKnownSector;
    int tickWindow;
    int credibilityThreshold;
};

// Table 5 row (threats.txt)
struct ThreatActor
{
    string category;    // Hijack or Cyber
    string name;
    string motive;
    int windowTicks;
};

// a missing flight during the game, kept in its own linked list
struct MissingFlight
{
    string flightName;
    string lastKnownSector;
    int tickWindow;
    int credibilityThreshold;
    int spawnTick;
    bool resolved;
    MissingFlight* next;
};

// an active cyber alert on one sector
struct CyberAlert
{
    string sector;
    string actor;
    string motive;
    int startTick;
    int window;
    bool active;
    bool corridorDisabled;
    bool towerDegraded;
    CyberAlert* next;
};

#endif
