#ifndef LEADERBOARD_H
#define LEADERBOARD_H

#include "Registration.h"
#include "SpaceGraph.h"
#include "GameData.h"

// one leaderboard row
struct LeaderEntry
{
    int number;
    string cro;
    string result;
    int credibility;
    int ticks;
    int crashes;
    int hijacks;
    int breaches;
    string date;
};

// Module 11: reading the input files and saving results
class LeaderBoard
{
public:
    LeaderBoard(const string& fileName = "leaderboard.txt");

    int loadFlights(const string& filename, Registration& registry, FlightNode*& scheduled);
    int loadCrew(const string& filename, Registration& registry);
    int loadAirspace(const string& filename, SpaceGraph& graph);
    int loadScenario(const string& filename, ScenarioEvent*& head);
    bool loadRules(const string& filename, GameRules& rules);
    int loadThreats(const string& filename, ThreatActor list[], int maxCount);
    int loadMissingProfiles(const string& filename, MissingProfile list[], int maxCount);
    int loadTextLines(const string& filename, string lines[], int maxCount);
    bool displayTextFile(const string& filename);
    bool fileExists(const string& filename);
    int countDataLines(const string& filename);

    bool saveResult(const string& commander, const string& result, int credibility, int ticks,
                    int crashes, int hijacks, int breaches);
    void displayLeaderboard();

    static void freeScenario(ScenarioEvent*& head);

private:
    string leaderboardFile;
    static bool ranksHigher(const LeaderEntry& a, const LeaderEntry& b);
};

#endif
