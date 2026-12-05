#ifndef GAMEENGINE_H
#define GAMEENGINE_H

#include "Registration.h"
#include "EmergencyLanding.h"
#include "CommandHistory.h"
#include "BSTflight.h"
#include "AVLflight.h"
#include "SpaceGraph.h"
#include "RadarSweep.h"
#include "RouteFinder.h"
#include "RadarMST.h"
#include "LeaderBoard.h"
#include "GameData.h"

const int MAX_MENU_LINES = 40;
const int MAX_THREATS = 20;
const int MAX_PROFILES = 20;

// Module 10: ties every module together into the playable loop
class GameEngine : public UndoTarget
{
public:
    GameEngine();
    ~GameEngine();

    void startup();
    void run();
    bool restoreSnapshot(const Snapshot& saved);

private:
    // files and fixed data
    LeaderBoard files;
    GameRules rules;
    string mainMenuLines[MAX_MENU_LINES];
    int mainMenuCount;
    string gameMenuLines[MAX_MENU_LINES];
    int gameMenuCount;
    ThreatActor threats[MAX_THREATS];
    int threatCount;
    MissingProfile profiles[MAX_PROFILES];
    int profileCount;

    // data structures for the current game (made with new, deleted after the game)
    Registration* registry;
    EmergencyLanding* dispatch;
    CommandHistory* history;
    BSTflight* manifest;
    AVLflight* flightIndex;
    SpaceGraph* airspace;
    RadarSweep* radar;
    RouteFinder* router;
    RadarMST* coverage;
    ScenarioEvent* scenario;
    FlightNode* scheduled;
    MissingFlight* missingList;
    CyberAlert* cyberList;

    // game state
    string croName;
    int tick;
    int credibility;
    int actionsLeft;
    bool gameOver;
    bool playerWon;
    string failureCause;
    bool towerDegraded;
    int nextSpawnTick;
    int landedCount;
    int resolvedCount;
    int crashCount;
    int hijackCount;
    int breachCount;
    int cyberBreachCount;
    int missingFoundCount;
    int warCounteredCount;

    // menus and screens (GameEngine.cpp)
    void showMainMenu();
    void showRules();
    void showAbout();
    void showGameMenu();
    void showTurnHeader();
    string radarLine(Flight* f);
    string flightStatusText(Flight* f);
    void showResultBox();

    // game setup and loop
    bool setupNewGame();
    void randomizeScenario();
    void playGame();
    void finishGame();
    void cleanupGame();
    void endGame(bool won, const string& cause);

    // simulation of one tick
    void advanceTick();
    void markLandingFlights();
    void moveFlights();
    void moveOneFlight(Flight* f, bool* runwayBusy);
    void landFlight(Flight* f, int runway);
    void checkFuel();
    void spawnScheduledFlights();
    Flight* spawnRandomFlight(int emergencyType, bool announce);
    void processEscalations();
    void emergencyFailed(Flight* f);
    void crashFlight(Flight* f, const string& reason);
    void fireScenarioEvents();

    // events
    Flight* pickEventTarget(const string& preferred);
    ThreatActor* pickThreat(const string& category);
    void fireHijack(const string& target);
    void fireCyber(const string& target);
    void fireFlightEmergency(int type, const string& target);
    void announceEmergency(Flight* f);
    void fireMissing(const string& name);
    Flight* activateHostile(const string& callsign);
    void announceWar(Flight* hostiles[], int count);
    void disableCyberCorridor(CyberAlert* alert);

    // helpers
    bool registerFlight(Flight* f);
    void removeFlightEverywhere(Flight* f);
    void syncDispatch(Flight* f);
    bool computeRoute(Flight* f);
    int askRunway(const string& prompt);
    int askSector(const string& prompt);
    bool isEmergencyRunway(int index);
    bool* emergencyRunwayMask();
    void changeCredibility(int delta);
    void wrongCommand(const string& message);
    void declareEmergency(Flight* f, int type, int window, const string& actor);
    void returnToNormalFlow(Flight* f);
    FlightState captureState(Flight* f);
    void applyState(Flight* f, const FlightState& state);
    Snapshot* makeSnapshot(Flight* f, const string& command, int group);
    int pendingEmergencyCount();
    CyberAlert* findCyberAlert(const string& sector, bool activeOnly);
    void refreshTowerStatus();
    bool isRoutingOption(int choice);
    string timeText();
    string ticksLeftText(int left);

    // menu actions (GameActions.cpp). return true if an action was used
    bool handleChoice(int choice, bool& endTurn);
    bool actionRegisterAircraft();
    bool actionRegisterCrew();
    bool actionSearchFlight();
    bool actionAddNormalArrival();
    bool actionAddEmergencyArrival();
    bool actionProcessNextLanding();
    bool actionClearFlight();
    bool actionRerouteFlight();
    bool actionIntercept();
    bool actionEscalatePriority();
    bool actionCounterCyber();
    bool actionUndo();
    void viewPendingArrivals();
    void viewCrew();
    void viewFlightRecords();
    void viewAirspace();
    bool actionBFS();
    bool actionDFS();
    bool actionSearchMissing();
    bool actionFastestRoute();
    bool actionMinimumCoverage();
    void viewTreeHeights();
    Snapshot* interceptFlight(Flight* f, int group);
};

#endif
