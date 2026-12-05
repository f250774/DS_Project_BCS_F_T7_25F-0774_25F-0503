#include "GameEngine.h"
#include "Utils.h"
#include <iostream>
#include <cstdlib>
#include <ctime>

// ---------------------------------------------------------------
// constructor / startup
// ---------------------------------------------------------------

GameEngine::GameEngine()
{
    rules.setDefaults();
    mainMenuCount = 0;
    gameMenuCount = 0;
    threatCount = 0;
    profileCount = 0;

    registry = nullptr;
    dispatch = nullptr;
    history = nullptr;
    manifest = nullptr;
    flightIndex = nullptr;
    airspace = nullptr;
    radar = nullptr;
    router = nullptr;
    coverage = nullptr;
    scenario = nullptr;
    scheduled = nullptr;
    missingList = nullptr;
    cyberList = nullptr;

    tick = 0;
    credibility = 0;
    actionsLeft = 0;
    gameOver = false;
    playerWon = false;
    towerDegraded = false;
    nextSpawnTick = 0;
    landedCount = resolvedCount = crashCount = hijackCount = 0;
    breachCount = cyberBreachCount = missingFoundCount = warCounteredCount = 0;

    srand((unsigned int)time(0));
}

GameEngine::~GameEngine()
{
    cleanupGame();
}

void GameEngine::startup()
{
    cout << "\n";
    cout << "   M A Y D A Y  -  4 0 4\n";
    cout << "   Real-Time Console Aviation Simulator\n\n";
    cout << "Loading game files...\n";

    const char* needed[] = { "flights.txt", "crew.txt", "airspace.txt", "scenario.txt", "rules.txt",
                             "about.txt", "gamemenu.txt", "mainmenu.txt", "threats.txt", "missing.txt" };
    for (int i = 0; i < 10; i++)
    {
        string name = needed[i];
        cout << "  " << padRight(name, 16);
        if (files.fileExists(name))
        {
            int lines = files.countDataLines(name);
            cout << "OK";
            if (name != "about.txt" && name != "gamemenu.txt" && name != "mainmenu.txt" && name != "rules.txt")
                cout << " (" << lines << " records)";
            cout << "\n";
        }
        else
            cout << "MISSING - defaults will be used where possible\n";
    }

    files.loadRules("rules.txt", rules);
    mainMenuCount = files.loadTextLines("mainmenu.txt", mainMenuLines, MAX_MENU_LINES);
    gameMenuCount = files.loadTextLines("gamemenu.txt", gameMenuLines, MAX_MENU_LINES);

    threatCount = files.loadThreats("threats.txt", threats, MAX_THREATS);
    if (threatCount == 0)
    {
        // Table 5 values if the file is not there
        string data[6][4] = { { "Hijack", "Dart Jet", "Political", "2" }, { "Hijack", "Overflow Jet", "Criminal", "3" },
                              { "Hijack", "Dangling Jet", "Unknown", "2" }, { "Cyber", "Phantom Root", "Radar Tempering", "2" },
                              { "Cyber", "Leak Air", "Communication Jamming", "3" }, { "Cyber", "Crack Heap", "Control Tower Intrusion", "1" } };
        for (int i = 0; i < 6; i++)
        {
            threats[i].category = data[i][0];
            threats[i].name = data[i][1];
            threats[i].motive = data[i][2];
            parseInt(data[i][3], threats[i].windowTicks);
        }
        threatCount = 6;
    }

    profileCount = files.loadMissingProfiles("missing.txt", profiles, MAX_PROFILES);
    if (profileCount == 0)
    {
        // Table 6 values if the file is not there
        string names[4] = { "MH370", "PK404", "FT739", "GA542" };
        string sectors[4] = { "Restricted Zone", "Syntax Sector (West)", "Cache Fly (East)", "Air Segment (North)" };
        int windows[4] = { 6, 9, 13, 15 };
        int creds[4] = { 63, 54, 40, 38 };
        for (int i = 0; i < 4; i++)
        {
            profiles[i].flightName = names[i];
            profiles[i].lastKnownSector = sectors[i];
            profiles[i].tickWindow = windows[i];
            profiles[i].credibilityThreshold = creds[i];
        }
        profileCount = 4;
    }
    cout << "Rules: " << rules.maxTicks << " ticks, starting credibility " << rules.startingCredibility
         << ", " << rules.actionsPerTurn << " actions per turn.\n";
}

// ---------------------------------------------------------------
// main menu
// ---------------------------------------------------------------

void GameEngine::run()
{
    while (true)
    {
        showMainMenu();
        string input = readLine("Choice: ");
        int choice = 0;
        if (!parseInt(input, choice) || choice < 1 || choice > 5)
        {
            cout << "Error: invalid choice \"" << input << "\". Please enter a number from 1 to 5.\n";
            continue;
        }
        if (choice == 1)
        {
            if (setupNewGame())
            {
                playGame();
                finishGame();
            }
        }
        else if (choice == 2)
            files.displayLeaderboard();
        else if (choice == 3)
            showAbout();
        else if (choice == 4)
            showRules();
        else
        {
            cout << "Thank you for playing MayDay-404!\n";
            return;
        }
    }
}

void GameEngine::showMainMenu()
{
    cout << "\n";
    printBorder();
    printBoxTitle("MAYDAY-404 - MAIN MENU");
    printBorder();
    int options = 0;
    for (int i = 0; i < mainMenuCount; i++)
    {
        string line = trimText(mainMenuLines[i]);
        if (line.length() > 0 && line[0] == '[')
        {
            printBoxLine("  " + line);
            options++;
        }
    }
    if (options == 0)
    {
        // fallback if mainmenu.txt is missing
        printBoxLine("  [1] New Game");
        printBoxLine("  [2] View Leader Board");
        printBoxLine("  [3] About");
        printBoxLine("  [4] Rules");
        printBoxLine("  [5] Exit");
    }
    printBorder();
}

void GameEngine::showAbout()
{
    cout << "\n";
    if (!files.displayTextFile("about.txt"))
        cout << "MayDay-404 - A Real-Time ATC Simulator\n(about.txt not found)\n";
}

void GameEngine::showRules()
{
    cout << "\n";
    printBorder();
    printBoxTitle("MAYDAY-404 - RULES");
    printBorder();
    printBoxLine("  Maximum ticks:            " + intToText(rules.maxTicks) + " (1 tick = 30 seconds)");
    printBoxLine("  Starting credibility:     " + intToText(rules.startingCredibility) + " (max " +
                 intToText(rules.maxCredibility) + ")");
    printBoxLine("  Actions per turn:         " + intToText(rules.actionsPerTurn));
    printBoxLine("  Emergency runways:        " + rules.emergencyRunways);
    printBorder();
    printBoxLine("  GAINS");
    printBoxLine("    Flight lands safely          " + signedText(rules.safeLandingGain));
    printBoxLine("    Hijack countered             " + signedText(rules.hijackCounterGain));
    printBoxLine("    Cyber alert countered        " + signedText(rules.cyberCounterGain));
    printBoxLine("    War aircraft intercepted     " + signedText(rules.warCounterGain));
    printBoxLine("    Missing flight located       " + signedText(rules.missingFoundGain));
    printBoxLine("  PENALTIES");
    printBoxLine("    Wrong command                " + signedText(-rules.wrongCommandPenalty));
    printBoxLine("    Failed hijack counter        " + signedText(-rules.failedHijackPenalty));
    printBoxLine("    Failed cyber counter         " + signedText(-rules.failedCyberPenalty));
    printBoxLine("    Emergency on runway 04/17    " + signedText(-rules.nonEmergencyRunwayPenalty));
    printBoxLine("    Medical casualty             " + signedText(-rules.medicalCasualtyPenalty));
    printBoxLine("    Crash                        " + signedText(-rules.crashPenalty));
    printBoxLine("    Tower degraded               extra -5 on every penalty");
    printBorder();
    printBoxLine("  WIN:  " + rules.winCondition);
    printBoxLine("  LOSE: " + rules.loseCondition);
    printBoxLine("  Free (no action): 13, 14, 15, 16, 22, 23. Option 24 counts as LOSE.");
    printBorder();
}

// game menu from gamemenu.txt, printed in two columns to keep it short
void GameEngine::showGameMenu()
{
    string options[MAX_MENU_LINES];
    int count = 0;
    string title = "";
    for (int i = 0; i < gameMenuCount; i++)
    {
        string line = trimText(gameMenuLines[i]);
        if (line.length() > 0 && line[0] == '[')
            options[count++] = line;
        else if (title == "" && containsText(line, "MayDay"))
        {
            // take the text between the = signs
            string clean = "";
            for (int k = 0; k < (int)line.length(); k++)
                if (line[k] != '=')
                    clean += line[k];
            title = trimText(clean);
        }
    }
    if (count == 0)
    {
        const char* fallback[] = { "[01] Register Aircraft", "[02] Register Crew Member", "[03] Search Flight by Call Sign",
            "[04] Add Normal Arrival", "[05] Add Emergency Arrival", "[06] Process Next Landing",
            "[07] Clear Flight for Runway", "[08] Reroute Flight", "[09] Intercept Aircraft", "[10] Escalate Priority",
            "[11] Counter Cyber Attack", "[12] Undo Last Command", "[13] Display Pending Arrivals",
            "[14] Display Crew Members", "[15] Display Flight Records", "[16] Display Airspace Network",
            "[17] BFS Radar Sweep", "[18] DFS Sector Traversal", "[19] Search for Missing Flight",
            "[20] Find Fastest Route to Runway", "[21] Generate Minimum Radar Coverage",
            "[22] Compare BST and AVL Heights", "[23] End Turn/Advance Tick", "[24] Exit to Main Menu" };
        for (int i = 0; i < 24; i++)
            options[count++] = fallback[i];
    }
    if (title == "")
        title = "MayDay-404";

    printBorder();
    printBoxTitle(title + " - GAME MENU");
    printBorder();
    int half = (count + 1) / 2;
    for (int i = 0; i < half; i++)
    {
        string left = "  " + padRight(options[i], 34);
        string right = (i + half < count) ? options[i + half] : "";
        printBoxLine(left + right);
    }
    printBorder();
}

// ---------------------------------------------------------------
// screens during the game
// ---------------------------------------------------------------

string GameEngine::timeText()
{
    int seconds = (tick - 1) * 30;
    if (seconds < 0)
        seconds = 0;
    return twoDigits(seconds / 60) + ":" + twoDigits(seconds % 60);
}

string GameEngine::ticksLeftText(int left)
{
    if (left == 1)
        return "1 tick left";
    return intToText(left) + " ticks left";
}

string GameEngine::flightStatusText(Flight* f)
{
    if (f->emergencyActive)
        return priorityName(f->emergencyType) + "!";
    if (f->cleared)
        return "CLEARED";
    if (f->routeLength >= 2 && f->routePos == f->routeLength - 2 && airspace->isRunway(f->route[f->routeLength - 1]))
        return "HOLDING";
    return "EN ROUTE";
}

string GameEngine::radarLine(Flight* f)
{
    return "  " + padRight("[" + sectorTag(f->currentSector) + "]", 10) + padRight(f->callsign, 8) +
           padRight(f->aircraftType, 16) + "-> " + padRight(shortName(f->assignedRunway), 11) +
           "Fuel " + padRight(twoDigits(f->fuelRemaining), 4) + flightStatusText(f);
}

int GameEngine::pendingEmergencyCount()
{
    int count = 0;
    for (FlightNode* n = registry->getHead(); n != nullptr; n = n->next)
        if (n->data->emergencyActive)
            count++;
    for (CyberAlert* a = cyberList; a != nullptr; a = a->next)
        if (a->active)
            count++;
    for (MissingFlight* m = missingList; m != nullptr; m = m->next)
        if (!m->resolved)
            count++;
    return count;
}

void GameEngine::showTurnHeader()
{
    cout << "\n";
    printBorder();
    printBoxLine("  TICK " + intToText(tick) + " / " + intToText(rules.maxTicks) + "   |   Time: " + timeText() +
                 "   |   Actions: " + intToText(actionsLeft) + "/" + intToText(rules.actionsPerTurn));
    printBorder();
    printBoxLine("  Credibility: " + intToText(credibility));
    printBoxLine("  Active Flights: " + padRight(intToText(registry->getFlightCount()), 6) +
                 "Pending Emergencies: " + intToText(pendingEmergencyCount()));
    if (towerDegraded)
        printBoxLine("  CONTROL TOWER DEGRADED: routing commands cost 2 actions");
    printBorder();
    printBoxLine("  RADAR");
    if (registry->getFlightCount() == 0)
        printBoxLine("  (no aircraft on radar)");
    for (FlightNode* n = registry->getHead(); n != nullptr; n = n->next)
        printBoxLine(radarLine(n->data));

    // alerts and warnings
    bool header = false;
    for (FlightNode* n = registry->getHead(); n != nullptr; n = n->next)
    {
        Flight* f = n->data;
        string text = "";
        if (f->emergencyActive)
        {
            int left = f->emergencyWindow - (tick - f->emergencyStartTick);
            text = "  ! " + f->callsign + " " + priorityName(f->emergencyType);
            if (f->threatActor != "")
                text += " (" + f->threatActor + ")";
            text += " - " + ticksLeftText(left);
        }
        else if (f->fuelRemaining <= 3)
            text = "  ~ " + f->callsign + " LOW FUEL - " + intToText(f->fuelRemaining) + " tick(s) of fuel";
        if (text != "")
        {
            if (!header)
            {
                printBorder();
                printBoxLine("  ALERTS");
                header = true;
            }
            printBoxLine(text);
        }
    }
    for (CyberAlert* a = cyberList; a != nullptr; a = a->next)
    {
        if (!a->active)
            continue;
        if (!header)
        {
            printBorder();
            printBoxLine("  ALERTS");
            header = true;
        }
        int left = a->window - (tick - a->startTick);
        string text = "  ! CYBER " + shortName(a->sector) + " (" + a->actor + ") - ";
        if (left > 0)
            text += ticksLeftText(left);
        else
            text += "corridor lost!";
        printBoxLine(text);
    }
    for (MissingFlight* m = missingList; m != nullptr; m = m->next)
    {
        if (m->resolved)
            continue;
        if (!header)
        {
            printBorder();
            printBoxLine("  ALERTS");
            header = true;
        }
        int left = m->tickWindow - (tick - m->spawnTick);
        printBoxLine("  ? MISSING " + m->flightName + " near " + shortName(m->lastKnownSector) + " - " +
                     ticksLeftText(left) + ", needs Cred >= " + intToText(m->credibilityThreshold));
    }
    printBorder();
    history->displayLastCommand();
}

void GameEngine::showResultBox()
{
    cout << "\n";
    printBorder();
    printBoxTitle(playerWon ? "YOU WIN" : "YOU LOSE");
    printBorder();
    printBoxLine("  CRO:                     " + croName);
    printBoxLine("  Final Credibility:       " + intToText(credibility));
    printBoxLine("  Ticks Used:              " + intToText(tick));
    printBoxLine("  Flights Landed Safely:   " + intToText(landedCount));
    printBoxLine("  Emergencies Resolved:    " + intToText(resolvedCount));
    printBoxLine("  Crashes:                 " + intToText(crashCount));
    printBoxLine("  Hijacks:                 " + intToText(hijackCount));
    printBoxLine("  Cyber Breaches:          " + intToText(cyberBreachCount));
    printBoxLine("  Missing Found:           " + intToText(missingFoundCount));
    printBoxLine("  War Countered:           " + intToText(warCounteredCount));
    if (!playerWon)
        printBoxLine("  Failure Cause:           " + failureCause);
    printBorder();
}

// ---------------------------------------------------------------
// new game
// ---------------------------------------------------------------

bool GameEngine::setupNewGame()
{
    // CRO name: not empty, no spaces (use _ or .)
    while (true)
    {
        croName = readLine("\nEnter CRO name: ");
        if (croName == "")
            cout << "Error: name cannot be empty.\n";
        else if (containsChar(croName, ' ') || containsChar(croName, '\t'))
            cout << "Error: name cannot have spaces. Use underscore (_) or dot (.) instead, e.g. Inshal_Mudassar\n";
        else if (containsChar(croName, '|'))
            cout << "Error: name cannot have the | character.\n";
        else if (croName.length() > 16)
            cout << "Error: name is too long (16 characters max).\n";
        else
            break;
    }

    cleanupGame();
    files.loadRules("rules.txt", rules);

    registry = new Registration();
    dispatch = new EmergencyLanding();
    history = new CommandHistory();
    manifest = new BSTflight();
    flightIndex = new AVLflight();
    airspace = new SpaceGraph();
    radar = new RadarSweep(airspace);
    router = new RouteFinder(airspace);
    coverage = new RadarMST(airspace);

    tick = 1;
    credibility = rules.startingCredibility;
    gameOver = false;
    playerWon = false;
    failureCause = "";
    towerDegraded = false;
    landedCount = resolvedCount = crashCount = hijackCount = 0;
    breachCount = cyberBreachCount = missingFoundCount = warCounteredCount = 0;

    if (files.loadAirspace("airspace.txt", *airspace) == 0)
    {
        cout << "Error: airspace.txt is missing or empty, the game cannot start.\n";
        cleanupGame();
        return false;
    }
    if (airspace->indexOf("Control Tower") == -1)
        cout << "Warning: airspace has no Control Tower sector, BFS searches start from the first sector.\n";

    // flights at tick 0 go to the registry, the rest wait in "scheduled"
    files.loadFlights("flights.txt", *registry, scheduled);
    files.loadCrew("crew.txt", *registry);
    files.loadScenario("scenario.txt", scenario);

    // fix sector/runway names to the real graph names, then add to the other structures
    FlightNode* node = registry->getHead();
    while (node != nullptr)
    {
        Flight* f = node->data;
        node = node->next;
        int sector = airspace->findSector(f->currentSector);
        if (sector == -1 || airspace->isRunway(sector))
        {
            cout << "Warning: " << f->callsign << " has unknown sector \"" << f->currentSector << "\", removed.\n";
            registry->removeFlight(f->callsign);
            continue;
        }
        f->currentSector = airspace->getName(sector);
        int runway = airspace->findSector(f->assignedRunway);
        if (runway == -1)
        {
            Route nearest = router->findNearestRunway(sector, nullptr);
            runway = nearest.found ? nearest.nodes[nearest.length - 1] : sector;
        }
        f->assignedRunway = airspace->getName(runway);
        f->pilotName = registry->pilotOf(f->callsign);
        f->normalSinceTick = tick;
        f->arrivalTick = 0;
        manifest->insert(f);
        flightIndex->insert(f);
        computeRoute(f);
        syncDispatch(f);
    }

    randomizeScenario();
    nextSpawnTick = tick + randomBetween(3, 5);

    cout << "Loading scenario... " << registry->getFlightCount() << " flights active. "
         << rules.maxTicks << " ticks to survive.\n";
    history->logCommand(tick, "NEW GAME", croName, "Shift started");
    return true;
}

// moves event ticks a little and lines the war flights up with their war event,
// so two games are never exactly the same
void GameEngine::randomizeScenario()
{
    int lastOriginal = -1;
    int lastShift = 0;
    for (ScenarioEvent* e = scenario; e != nullptr; e = e->next)
    {
        int shift = 0;
        if (e->tick == lastOriginal)
            shift = lastShift;   // events on the same tick stay together (furball)
        else
            shift = randomBetween(-1, 1);
        lastOriginal = e->tick;
        lastShift = shift;
        int newTick = e->tick + shift;
        if (newTick < 2)
            newTick = 2;
        if (newTick > rules.maxTicks - 3)
            newTick = rules.maxTicks - 3;
        if (newTick < 2)
            newTick = 2;
        e->tick = newTick;
    }
    // war targets arrive on the same tick as their war event
    for (ScenarioEvent* e = scenario; e != nullptr; e = e->next)
    {
        if (!equalsIgnoreCase(e->eventType, "War"))
            continue;
        for (FlightNode* n = scheduled; n != nullptr; n = n->next)
            if (equalsIgnoreCase(n->data->callsign, e->target))
                n->data->arrivalTick = e->tick;
    }
}

void GameEngine::cleanupGame()
{
    // registry deletes the flights, so the others must go first
    delete coverage;
    delete router;
    delete radar;
    delete flightIndex;
    delete manifest;
    delete dispatch;
    delete history;
    delete registry;
    delete airspace;
    coverage = nullptr;
    router = nullptr;
    radar = nullptr;
    flightIndex = nullptr;
    manifest = nullptr;
    dispatch = nullptr;
    history = nullptr;
    registry = nullptr;
    airspace = nullptr;

    LeaderBoard::freeScenario(scenario);
    while (scheduled != nullptr)
    {
        FlightNode* next = scheduled->next;
        delete scheduled->data;
        delete scheduled;
        scheduled = next;
    }
    while (missingList != nullptr)
    {
        MissingFlight* next = missingList->next;
        delete missingList;
        missingList = next;
    }
    while (cyberList != nullptr)
    {
        CyberAlert* next = cyberList->next;
        delete cyberList;
        cyberList = next;
    }
}

// ---------------------------------------------------------------
// main game loop
// ---------------------------------------------------------------

void GameEngine::playGame()
{
    fireScenarioEvents();
    while (!gameOver)
    {
        actionsLeft = rules.actionsPerTurn;
        bool endTurn = false;
        showTurnHeader();
        showGameMenu();
        while (!gameOver && !endTurn && actionsLeft > 0)
        {
            if (actionsLeft < rules.actionsPerTurn)
            {
                cout << "Tick " << tick << "/" << rules.maxTicks << " | Actions left: " << actionsLeft << "/"
                     << rules.actionsPerTurn << " | Credibility: " << credibility << "\n";
            }
            string input = readLine("Choice: ");
            int choice = 0;
            if (!parseInt(input, choice) || choice < 1 || choice > 24)
            {
                wrongCommand("invalid menu choice \"" + input + "\".");
                continue;
            }
            if (handleChoice(choice, endTurn))
            {
                int cost = (towerDegraded && isRoutingOption(choice)) ? 2 : 1;
                actionsLeft -= cost;
                if (actionsLeft < 0)
                    actionsLeft = 0;
            }
        }
        if (gameOver)
            break;
        if (!endTurn)
            cout << "[All " << rules.actionsPerTurn << " actions used - turn ends automatically]\n";
        cout << "[End Turn - advancing to next tick]\n";
        advanceTick();
    }
}

void GameEngine::endGame(bool won, const string& cause)
{
    if (gameOver)
        return;
    gameOver = true;
    playerWon = won;
    failureCause = cause;
}

void GameEngine::finishGame()
{
    showResultBox();
    if (files.saveResult(croName, playerWon ? "WIN" : "LOSE", credibility, tick, crashCount, hijackCount, breachCount))
        cout << "Result saved to leaderboard.\n";

    // tower files the minimum radar coverage report at mission end
    cout << "\nMission-end infrastructure report:";
    coverage->computeMST();
    coverage->displayMST();
    cleanupGame();
}

// ---------------------------------------------------------------
// one tick of simulation
// ---------------------------------------------------------------

void GameEngine::advanceTick()
{
    tick++;
    cout << "\n--- TICK " << tick << " / " << rules.maxTicks << " ---\n";
    cout << "Simulation advance:\n";
    // fuel first (like the sample), flights that touch down this tick do not burn fuel
    markLandingFlights();
    registry->updateAllFlights();
    moveFlights();
    if (!gameOver)
        checkFuel();
    if (!gameOver)
        spawnScheduledFlights();
    if (!gameOver && tick < rules.maxTicks - 1 && tick >= nextSpawnTick)
    {
        // a new flight every 3-5 ticks, sometimes with a problem on board
        int roll = randomBetween(1, 100);
        int type = PRIORITY_NORMAL;
        if (roll > 88)
            type = PRIORITY_MECHANICAL;
        else if (roll > 76)
            type = PRIORITY_WEATHER;
        else if (roll > 64)
            type = PRIORITY_MEDICAL;
        spawnRandomFlight(type, true);
        nextSpawnTick = tick + randomBetween(3, 5);
    }
    if (!gameOver)
        processEscalations();
    if (!gameOver)
        fireScenarioEvents();
    if (!gameOver && credibility <= 0)
        endGame(false, "Credibility reached zero");
    if (!gameOver && tick >= rules.maxTicks)
    {
        cout << "Simulation advance complete. BitLand made it through all " << rules.maxTicks << " ticks.\n";
        endGame(true, "");
    }
}

// finds the flights that will touch down this tick (same rules as moveOneFlight)
void GameEngine::markLandingFlights()
{
    int n = airspace->getSectorCount();
    bool* runwayBusy = new bool[n];
    for (int i = 0; i < n; i++)
        runwayBusy[i] = false;
    for (FlightNode* node = registry->getHead(); node != nullptr; node = node->next)
    {
        Flight* f = node->data;
        f->landingNow = false;
        if (!f->cleared || f->routeLength < 2 || f->routePos + 1 != f->routeLength - 1)
            continue;
        int from = f->route[f->routePos];
        int to = f->route[f->routePos + 1];
        int weight = airspace->getWeight(from, to);
        if (weight > 0 && airspace->isRunway(to) && f->edgeProgress + 1 >= weight && !runwayBusy[to])
        {
            runwayBusy[to] = true;
            f->landingNow = true;
        }
    }
    delete[] runwayBusy;
}

void GameEngine::moveFlights()
{
    int n = airspace->getSectorCount();
    bool* runwayBusy = new bool[n];
    for (int i = 0; i < n; i++)
        runwayBusy[i] = false;

    FlightNode* node = registry->getHead();
    while (node != nullptr && !gameOver)
    {
        Flight* f = node->data;
        node = node->next;   // save next first, landing deletes the node
        moveOneFlight(f, runwayBusy);
    }
    delete[] runwayBusy;
}

// moves one flight one step along its route.
// a flight that is not cleared waits next to its runway (holding)
void GameEngine::moveOneFlight(Flight* f, bool* runwayBusy)
{
    if (f->routeLength < 2 && !computeRoute(f))
        return;
    if (f->routeLength < 2)
        return;

    int from = f->route[f->routePos];
    int to = f->route[f->routePos + 1];
    int weight = airspace->getWeight(from, to);
    if (weight <= 0)
    {
        // corridor got disabled, find another way
        cout << "  " << f->callsign << " vectored around the disabled corridor " << shortName(airspace->getName(from))
             << " - " << shortName(airspace->getName(to)) << ".\n";
        if (!computeRoute(f) || f->routeLength < 2)
        {
            cout << "  " << f->callsign << " has no route, holding in " << f->currentSector << ".\n";
            return;
        }
        from = f->route[f->routePos];
        to = f->route[f->routePos + 1];
        weight = airspace->getWeight(from, to);
    }

    bool lastLeg = (f->routePos + 1 == f->routeLength - 1);
    bool toRunway = airspace->isRunway(to);
    if (lastLeg && toRunway && !f->cleared)
        return;   // holding pattern until cleared

    f->edgeProgress++;
    if (f->edgeProgress < weight)
    {
        cout << "  " << f->callsign << " en route " << shortName(airspace->getName(from)) << " -> "
             << shortName(airspace->getName(to)) << " (" << f->edgeProgress << "/" << weight << ")\n";
        return;
    }

    if (lastLeg && toRunway)
    {
        if (runwayBusy[to])
        {
            cout << "  " << f->callsign << ": \"Go around, " << shortName(airspace->getName(to))
                 << " is occupied.\" Landing next tick.\n";
            f->edgeProgress = weight - 1;
            return;
        }
        runwayBusy[to] = true;
        cout << "  " << f->callsign << " traversed " << shortName(airspace->getName(from)) << " -> "
             << shortName(airspace->getName(to)) << " (" << weight << " tick" << (weight > 1 ? "s" : "") << "). LANDED.\n";
        landFlight(f, to);
        return;
    }

    f->routePos++;
    f->edgeProgress = 0;
    f->currentSector = airspace->getName(to);
    cout << "  " << f->callsign << " traversed " << shortName(airspace->getName(from)) << " -> "
         << shortName(airspace->getName(to)) << " (" << weight << " tick" << (weight > 1 ? "s" : "") << ").\n";
}

void GameEngine::landFlight(Flight* f, int runway)
{
    string callsign = f->callsign;
    bool wasEmergency = f->priorityLevel <= PRIORITY_MECHANICAL;
    cout << callsign << " landed safely. ";
    landedCount++;
    changeCredibility(rules.safeLandingGain);
    if (f->emergencyActive)
    {
        resolvedCount++;
        cout << "  " << priorityName(f->emergencyType) << " emergency on " << callsign << " resolved.\n";
    }
    if (wasEmergency && !isEmergencyRunway(runway))
    {
        cout << "  Emergency aircraft used non-emergency " << shortName(airspace->getName(runway)) << ". ";
        changeCredibility(-rules.nonEmergencyRunwayPenalty);
    }
    history->logCommand(tick, "LANDED", callsign, "Landed on " + shortName(airspace->getName(runway)));
    removeFlightEverywhere(f);
}

void GameEngine::checkFuel()
{
    FlightNode* node = registry->getHead();
    while (node != nullptr && !gameOver)
    {
        Flight* f = node->data;
        node = node->next;
        if (f->fuelRemaining <= 0)
            crashFlight(f, "ran out of fuel");
        else if (f->fuelRemaining == 1)
            cout << "  SQUAWK 7700: " << f->callsign << " has 1 tick of fuel left!\n";
    }
}

void GameEngine::crashFlight(Flight* f, const string& reason)
{
    string callsign = f->callsign;
    cout << "\n";
    printBorder();
    printBoxLine("  *** SQUAWK 7700 - CRASH ***");
    printBoxLine("  " + callsign + " " + reason + ".");
    printBoxLine("  " + intToText(f->passengerCount) + " souls on board.");
    printBorder();
    crashCount++;
    changeCredibility(-rules.crashPenalty);
    history->logCommand(tick, "CRASHED", callsign, reason);
    removeFlightEverywhere(f);
    endGame(false, callsign + " crashed (" + reason + ")");
}

// flights from flights.txt whose arrival tick has come (not war targets, those come with the event)
void GameEngine::spawnScheduledFlights()
{
    FlightNode* prev = nullptr;
    FlightNode* node = scheduled;
    while (node != nullptr)
    {
        FlightNode* next = node->next;
        Flight* f = node->data;
        bool isWarTarget = false;
        for (ScenarioEvent* e = scenario; e != nullptr; e = e->next)
            if (equalsIgnoreCase(e->eventType, "War") && equalsIgnoreCase(e->target, f->callsign) && e->tick >= tick)
                isWarTarget = true;
        if (f->arrivalTick <= tick && !isWarTarget)
        {
            if (prev == nullptr)
                scheduled = next;
            else
                prev->next = next;
            delete node;
            if (registerFlight(f))
                cout << "  [RADAR] New contact: " << f->callsign << " " << f->aircraftType << " in "
                     << f->currentSector << ".\n";
        }
        else
            prev = node;
        node = next;
    }
}

// makes a new BlackBox flight at a random sector
Flight* GameEngine::spawnRandomFlight(int emergencyType, bool announce)
{
    const char* types[] = { "Airbus A320neo", "Viking DHC-8", "ATR 72", "MedEvac-1" };
    int minPax[] = { 140, 37, 64, 1 };
    int maxPax[] = { 195, 78, 78, 6 };
    const char* towns[] = { "NullVoid", "Hakuna", "BitLand", "NeverLand", "Haboot", "Suood", "TownsWill" };

    Flight* f = new Flight();
    do
    {
        f->callsign = "BB-" + intToText(randomBetween(100, 999));
    } while (registry->findFlight(f->callsign) != nullptr || registry->pilotOf(f->callsign) != "");

    int t = randomBetween(0, 2);
    if (emergencyType == PRIORITY_MEDICAL && randomBetween(0, 1) == 1)
        t = 3;
    f->aircraftType = types[t];
    f->passengerCount = randomBetween(minPax[t], maxPax[t]);
    f->airline = "BlackBox";
    f->origin = towns[randomBetween(0, 6)];
    f->destination = "BitLand";
    f->fuelRemaining = randomBetween(10, 16);
    f->arrivalTick = tick;

    // any sector that is not a runway or the restricted zone
    int n = airspace->getSectorCount();
    int choices = 0;
    for (int i = 0; i < n; i++)
        if (!airspace->isRunway(i) && !airspace->isRestricted(i))
            choices++;
    int pick = randomBetween(0, choices - 1);
    int sector = 0;
    for (int i = 0; i < n; i++)
    {
        if (!airspace->isRunway(i) && !airspace->isRestricted(i))
        {
            if (pick == 0)
            {
                sector = i;
                break;
            }
            pick--;
        }
    }
    f->currentSector = airspace->getName(sector);

    bool* mask = nullptr;
    if (emergencyType != PRIORITY_NORMAL)
        mask = emergencyRunwayMask();
    Route nearest = router->findNearestRunway(sector, mask);
    delete[] mask;
    if (!nearest.found)
        nearest = router->findNearestRunway(sector, nullptr);
    f->assignedRunway = nearest.found ? airspace->getName(nearest.nodes[nearest.length - 1]) : f->currentSector;

    f->pilotName = registry->assignStandbyPilot(f->callsign);
    if (!registerFlight(f))
        return nullptr;

    if (announce)
    {
        cout << "  [RADAR] New contact: " << f->callsign << " " << f->aircraftType << " entered " << f->currentSector
             << ", assigned " << shortName(f->assignedRunway) << ".";
        if (f->pilotName != "")
            cout << " Pilot: " << f->pilotName << ".";
        cout << "\n";
    }
    if (emergencyType != PRIORITY_NORMAL)
    {
        declareEmergency(f, emergencyType, defaultEscalationWindow(emergencyType), "");
        announceEmergency(f);
    }
    return f;
}

// checks every timer: flights in emergency, cyber alerts, missing flights, long held normal flights
void GameEngine::processEscalations()
{
    FlightNode* node = registry->getHead();
    while (node != nullptr && !gameOver)
    {
        Flight* f = node->data;
        node = node->next;
        if (f->emergencyActive)
        {
            int left = f->emergencyWindow - (tick - f->emergencyStartTick);
            if (left <= 0)
                emergencyFailed(f);
            else if (left == 1)
                cout << "  SQUAWK 7700: " << f->callsign << " " << priorityName(f->emergencyType)
                     << " - 1 tick left before failure!\n";
        }
        else if (!f->hostile && !f->cleared && f->priorityLevel == PRIORITY_NORMAL &&
                 tick - f->normalSinceTick >= defaultEscalationWindow(PRIORITY_NORMAL))
        {
            // normal arrival kept waiting for 8 ticks starts running out of fuel
            cout << "  " << f->callsign << " held for " << defaultEscalationWindow(PRIORITY_NORMAL)
                 << " ticks and is now low on fuel.\n";
            declareEmergency(f, PRIORITY_FUEL, defaultEscalationWindow(PRIORITY_FUEL), "");
            announceEmergency(f);
        }
    }

    for (CyberAlert* a = cyberList; a != nullptr && !gameOver; a = a->next)
    {
        if (!a->active)
            continue;
        int elapsed = tick - a->startTick;
        if (elapsed >= a->window + 2)
        {
            cyberBreachCount++;
            breachCount++;
            cout << "\n";
            printBorder();
            printBoxLine("  *** CYBER BREACH ***");
            printBoxLine("  " + a->actor + " has full control of " + a->sector + ".");
            printBorder();
            history->logCommand(tick, "BREACH", a->sector, "Cyber breach by " + a->actor);
            endGame(false, "Cyber breach by " + a->actor);
        }
        else if (elapsed >= a->window + 1 && !a->towerDegraded)
        {
            a->towerDegraded = true;
            refreshTowerStatus();
            cout << "\n";
            printBorder();
            printBoxLine("  *** CONTROL TOWER DEGRADED ***");
            printBoxLine("  " + a->actor + " is inside the tower network.");
            printBoxLine("  Routing commands now cost 2 actions, every penalty is 5 more.");
            printBoxLine("  Counter it next tick or it becomes a BREACH.");
            printBorder();
        }
        else if (elapsed >= a->window && !a->corridorDisabled)
        {
            disableCyberCorridor(a);
        }
        else if (a->window - elapsed == 1)
        {
            cout << "  Cyber alert on " << a->sector << ": 1 tick before a corridor goes down!\n";
        }
    }

    for (MissingFlight* m = missingList; m != nullptr && !gameOver; m = m->next)
    {
        if (m->resolved)
            continue;
        int left = m->tickWindow - (tick - m->spawnTick);
        if (left <= 0)
        {
            breachCount++;
            cout << "\n";
            printBorder();
            printBoxLine("  *** RESTRICTED ZONE BREACH - HIJACK ALARM ***");
            printBoxLine("  " + m->flightName + " was never located and entered the Restricted Zone.");
            printBorder();
            history->logCommand(tick, "BREACH", m->flightName, "Missing flight breached Restricted Zone");
            endGame(false, m->flightName + " breached the Restricted Zone (hijack alarm)");
        }
        else if (left <= 2)
            cout << "  Squawk 7600: " << m->flightName << " still silent, " << ticksLeftText(left) << " to find it.\n";
    }
}

// what happens when an emergency timer runs out
void GameEngine::emergencyFailed(Flight* f)
{
    string callsign = f->callsign;
    switch (f->emergencyType)
    {
    case PRIORITY_WAR:
        breachCount++;
        cout << "\n";
        printBorder();
        printBoxLine("  *** WAR FAILURE ***");
        printBoxLine("  Bandit " + callsign + " was not intercepted and struck BitLand.");
        printBorder();
        history->logCommand(tick, "WAR FAIL", callsign, "Hostile not intercepted");
        endGame(false, "War failure - bandit " + callsign + " not intercepted");
        break;
    case PRIORITY_HIJACK:
        hijackCount++;
        cout << "\n";
        printBorder();
        printBoxLine("  *** HIJACK SUCCESSFUL ***");
        printBoxLine("  " + callsign + " disappeared from radar. " + f->threatActor + " took the aircraft.");
        printBorder();
        changeCredibility(-rules.failedHijackPenalty);
        history->logCommand(tick, "HIJACKED", callsign, "Not intercepted in time");
        removeFlightEverywhere(f);
        endGame(false, callsign + " hijacked");
        break;
    case PRIORITY_MEDICAL:
        cout << "  MAYDAY: passenger casualty on " << callsign << ". ";
        changeCredibility(-rules.medicalCasualtyPenalty);
        history->logCommand(tick, "CASUALTY", callsign, "Medical emergency not landed in time");
        returnToNormalFlow(f);
        break;
    case PRIORITY_WEATHER:
        crashFlight(f, "was forced down by weather (not rerouted)");
        break;
    case PRIORITY_FUEL:
        crashFlight(f, "ran out of fuel (bingo not handled)");
        break;
    case PRIORITY_MECHANICAL:
        crashFlight(f, "had an engine blast (mechanical failure)");
        break;
    default:
        returnToNormalFlow(f);
        break;
    }
}

// ---------------------------------------------------------------
// scenario events
// ---------------------------------------------------------------

void GameEngine::fireScenarioEvents()
{
    Flight* hostiles[10];
    int hostileCount = 0;
    for (ScenarioEvent* e = scenario; e != nullptr && !gameOver; e = e->next)
    {
        if (e->tick != tick)
            continue;
        string type = toLowerText(e->eventType);
        if (type == "hijack")
            fireHijack(e->target);
        else if (type == "cyber")
            fireCyber(e->target);
        else if (type == "fuel")
            fireFlightEmergency(PRIORITY_FUEL, e->target);
        else if (type == "medical")
            fireFlightEmergency(PRIORITY_MEDICAL, e->target);
        else if (type == "weather")
            fireFlightEmergency(PRIORITY_WEATHER, e->target);
        else if (type == "mechanical")
            fireFlightEmergency(PRIORITY_MECHANICAL, e->target);
        else if (type == "missing")
            fireMissing(e->target);
        else if (type == "war")
        {
            Flight* h = activateHostile(e->target);
            if (h != nullptr && hostileCount < 10)
                hostiles[hostileCount++] = h;
        }
        else if (type == "normal")
            spawnRandomFlight(PRIORITY_NORMAL, true);
        else
            cout << "Warning: unknown scenario event \"" << e->eventType << "\" ignored.\n";
    }
    if (hostileCount > 0)
        announceWar(hostiles, hostileCount);
}

// random active BlackBox flight with no emergency (the scenario target is one of the choices)
Flight* GameEngine::pickEventTarget(const string& preferred)
{
    // half the time we keep the flight named in scenario.txt (if it is still flying and free)
    Flight* named = registry->findFlight(preferred);
    if (named != nullptr && !named->hostile && !named->emergencyActive && randomBetween(0, 1) == 0)
        return named;
    int count = 0;
    for (FlightNode* n = registry->getHead(); n != nullptr; n = n->next)
        if (!n->data->hostile && !n->data->emergencyActive)
            count++;
    if (count == 0)
        return nullptr;
    int pick = randomBetween(0, count - 1);
    for (FlightNode* n = registry->getHead(); n != nullptr; n = n->next)
    {
        if (!n->data->hostile && !n->data->emergencyActive)
        {
            if (pick == 0)
                return n->data;
            pick--;
        }
    }
    return nullptr;
}

ThreatActor* GameEngine::pickThreat(const string& category)
{
    int count = 0;
    for (int i = 0; i < threatCount; i++)
        if (equalsIgnoreCase(threats[i].category, category))
            count++;
    if (count == 0)
        return nullptr;
    int pick = randomBetween(0, count - 1);
    for (int i = 0; i < threatCount; i++)
    {
        if (equalsIgnoreCase(threats[i].category, category))
        {
            if (pick == 0)
                return &threats[i];
            pick--;
        }
    }
    return nullptr;
}

void GameEngine::fireHijack(const string& target)
{
    Flight* f = pickEventTarget(target);
    if (f == nullptr)
        f = spawnRandomFlight(PRIORITY_NORMAL, true);
    if (f == nullptr)
        return;
    ThreatActor* actor = pickThreat("Hijack");
    int window = actor != nullptr ? actor->windowTicks : defaultEscalationWindow(PRIORITY_HIJACK);
    string actorName = actor != nullptr ? actor->name : "Unknown group";
    declareEmergency(f, PRIORITY_HIJACK, window, actorName);

    cout << "\n";
    printBorder();
    printBoxLine("  *** MAYDAY MAYDAY MAYDAY ***");
    printBoxLine("  " + f->callsign + ": \"Mayday, Mayday, Mayday, this is " + f->callsign + ",");
    printBoxLine("           suspected hijack, squawking 7500.");
    printBoxLine("           Request immediate assistance.\"");
    printBoxLine("");
    printBoxLine("  THREAT:    " + actorName + (actor != nullptr ? " (" + actor->motive + " motive)" : ""));
    printBoxLine("  PRIORITY:  HIJACK (Level 2)");
    printBoxLine("  WINDOW:    " + intToText(window) + " ticks");
    printBorder();
    cout << "CRO: \"Roger " << f->callsign << ", vector to Holding Delta, intercept team standby.\"\n";
    cout << f->callsign << ": \"Wilco.\"\n";
}

void GameEngine::fireCyber(const string& target)
{
    // pick a random sector (not a runway, not the restricted zone, not already under attack)
    int n = airspace->getSectorCount();
    int candidates[64];
    int count = 0;
    for (int i = 0; i < n && count < 64; i++)
        if (!airspace->isRunway(i) && !airspace->isRestricted(i) && findCyberAlert(airspace->getName(i), true) == nullptr)
            candidates[count++] = i;
    int sector = airspace->findSector(target);
    if (count > 0)
        sector = candidates[randomBetween(0, count - 1)];
    if (sector == -1)
        return;

    ThreatActor* actor = pickThreat("Cyber");
    CyberAlert* alert = new CyberAlert;
    alert->sector = airspace->getName(sector);
    alert->actor = actor != nullptr ? actor->name : "Unknown group";
    alert->motive = actor != nullptr ? actor->motive : "Unknown";
    alert->window = actor != nullptr ? actor->windowTicks : 2;
    alert->startTick = tick;
    alert->active = true;
    alert->corridorDisabled = false;
    alert->towerDegraded = false;
    alert->next = cyberList;
    cyberList = alert;
    history->logCommand(tick, "ALERT", alert->sector, "Cyber intrusion by " + alert->actor);

    cout << "\n";
    printBorder();
    printBoxLine("  *** CYBER ALERT ***");
    printBoxLine("  Radar Relay (" + shortName(alert->sector) + " " + sectorTag(alert->sector) + ") reports");
    printBoxLine("  intrusion by " + alert->actor + " (" + alert->motive + ").");
    printBoxLine("");
    printBoxLine("  PRIORITY:  CYBER (Level 3)");
    printBoxLine("  WINDOW:    " + intToText(alert->window) + " tick" + (alert->window > 1 ? "s" : ""));
    printBoxLine("  If not countered: 1 corridor disabled.");
    printBorder();
}

// knocks out one corridor next to the attacked sector, tries not to cut the airspace in two
void GameEngine::disableCyberCorridor(CyberAlert* alert)
{
    int sector = airspace->indexOf(alert->sector);
    int tower = airspace->indexOf("Control Tower");
    if (tower == -1)
        tower = 0;
    int n = airspace->getSectorCount();
    int options[64];
    int count = 0;
    for (EdgeNode* e = airspace->getNeighbours(sector); e != nullptr && count < 64; e = e->next)
        if (!e->disabled)
            options[count++] = e->to;
    alert->corridorDisabled = true;
    if (count == 0)
        return;

    int start = randomBetween(0, count - 1);
    int chosen = -1;
    for (int k = 0; k < count && chosen == -1; k++)
    {
        int other = options[(start + k) % count];
        airspace->disableCorridor(sector, other);
        bool connected = true;
        for (int v = 0; v < n && connected; v++)
            if (!radar->isReachable(tower, v))
                connected = false;
        if (connected)
            chosen = other;
        else
            airspace->enableCorridor(sector, other);
    }
    if (chosen == -1)
    {
        chosen = options[start];
        airspace->disableCorridor(sector, chosen);
    }

    cout << "\n";
    printBorder();
    printBoxLine("  *** CYBER ALERT ESCALATED ***");
    printBoxLine("  " + alert->actor + " took down the corridor");
    printBoxLine("  " + alert->sector + " <-> " + airspace->getName(chosen));
    printBoxLine("  Flights using it will be vectored around.");
    printBorder();
    changeCredibility(-rules.failedCyberPenalty);
    history->logCommand(tick, "CORRIDOR", alert->sector, "Disabled corridor to " + airspace->getName(chosen));
}

void GameEngine::fireFlightEmergency(int type, const string& target)
{
    Flight* f = pickEventTarget(target);
    if (f == nullptr)
    {
        spawnRandomFlight(type, true);
        return;
    }
    declareEmergency(f, type, defaultEscalationWindow(type), "");
    announceEmergency(f);
}

void GameEngine::announceEmergency(Flight* f)
{
    int type = f->emergencyType;
    bool mayday = (type == PRIORITY_MEDICAL || type == PRIORITY_MECHANICAL);
    string call = mayday ? "Mayday" : "Pan-Pan";
    string reason;
    if (type == PRIORITY_FUEL)
        reason = "bingo fuel, requesting immediate landing.";
    else if (type == PRIORITY_MEDICAL)
        reason = "medical emergency on board, need to land.";
    else if (type == PRIORITY_WEATHER)
        reason = "storm cell ahead, requesting reroute.";
    else
        reason = "engine failure, requesting immediate landing.";

    cout << "\n";
    printBorder();
    printBoxLine(mayday ? "  *** MAYDAY MAYDAY MAYDAY ***" : "  *** PAN-PAN PAN-PAN PAN-PAN ***");
    printBoxLine("  " + f->callsign + ": \"" + call + ", " + call + ", " + call + ", this is " + f->callsign + ",");
    printBoxLine("           " + reason + "\"");
    printBoxLine("");
    printBoxLine("  PRIORITY:  " + priorityName(type) + " (Level " + intToText(type) + ")");
    printBoxLine("  WINDOW:    " + intToText(f->emergencyWindow) + " ticks");
    printBorder();
}

void GameEngine::fireMissing(const string& name)
{
    int index = -1;
    for (int i = 0; i < profileCount; i++)
        if (equalsIgnoreCase(profiles[i].flightName, name))
            index = i;
    if (index == -1)
        index = randomBetween(0, profileCount - 1);
    for (MissingFlight* m = missingList; m != nullptr; m = m->next)
        if (m->flightName == profiles[index].flightName)
            return;   // already missing

    int sector = airspace->findSector(profiles[index].lastKnownSector);
    if (sector == -1)
    {
        cout << "Warning: missing flight sector \"" << profiles[index].lastKnownSector << "\" is not in the airspace.\n";
        return;
    }
    MissingFlight* m = new MissingFlight;
    m->flightName = profiles[index].flightName;
    m->lastKnownSector = airspace->getName(sector);
    m->tickWindow = profiles[index].tickWindow;
    m->credibilityThreshold = profiles[index].credibilityThreshold;
    m->spawnTick = tick;
    m->resolved = false;
    m->next = missingList;
    missingList = m;
    history->logCommand(tick, "ALERT", m->flightName, "Lost from radar");

    cout << "\n";
    printBorder();
    printBoxLine("  *** MISSING FLIGHT ***");
    printBoxLine("  " + m->flightName + " lost radar contact over " + m->lastKnownSector + ".");
    printBoxLine("  Last known position recorded.");
    printBoxLine("");
    printBoxLine("  BFS search window: " + intToText(m->tickWindow) + " ticks.");
    printBoxLine("  Credibility threshold: " + intToText(m->credibilityThreshold) + "  (current: " +
                 intToText(credibility) + ")");
    printBorder();
}

Flight* GameEngine::activateHostile(const string& callsign)
{
    Flight* f = registry->findFlight(callsign);
    if (f == nullptr)
    {
        FlightNode* prev = nullptr;
        for (FlightNode* n = scheduled; n != nullptr; n = n->next)
        {
            if (equalsIgnoreCase(n->data->callsign, callsign))
            {
                f = n->data;
                if (prev == nullptr)
                    scheduled = n->next;
                else
                    prev->next = n->next;
                delete n;
                break;
            }
            prev = n;
        }
        if (f == nullptr)
        {
            cout << "Warning: war target " << callsign << " not found in flights.txt.\n";
            return nullptr;
        }
        if (!registerFlight(f))
            return nullptr;
    }
    f->hostile = true;
    declareEmergency(f, PRIORITY_WAR, defaultEscalationWindow(PRIORITY_WAR), "NullAir");
    return f;
}

void GameEngine::announceWar(Flight* hostiles[], int count)
{
    // furball = more than one hostile in the same sector
    bool furball = false;
    for (int i = 0; i < count; i++)
        for (int j = i + 1; j < count; j++)
            if (hostiles[i]->currentSector == hostiles[j]->currentSector)
                furball = true;

    string names = "";
    for (int i = 0; i < count; i++)
    {
        if (i > 0)
            names += " AND ";
        names += hostiles[i]->callsign;
    }

    // a friendly flight makes the check six call if there is one
    string caller = "";
    for (FlightNode* n = registry->getHead(); n != nullptr; n = n->next)
        if (!n->data->hostile)
        {
            caller = n->data->callsign;
            break;
        }

    cout << "\n";
    printBorder();
    printBoxLine(furball ? "  *** CHECK SIX - WAR EVENT - FURBALL ***" : "  *** CHECK SIX - WAR EVENT ***");
    if (caller != "")
    {
        printBoxLine("  " + caller + ": \"Check six, bandit on your tail.");
        printBoxLine("           Winchester, returning to base.\"");
    }
    printBoxLine("");
    printBoxLine("  THREAT:    NullAir hostiles - " + names);
    printBoxLine("  LOCATION:  " + hostiles[0]->currentSector + (furball ? " - both in same sector" : ""));
    printBoxLine("  PRIORITY:  WAR (Level 1)");
    printBoxLine("  WINDOW:    " + intToText(defaultEscalationWindow(PRIORITY_WAR)) + " ticks");
    printBoxLine("  Failure:   Mission fail if not handled.");
    printBorder();
    if (furball)
        cout << "CRO: \"Furball, furball - multiple bandits in " << shortName(hostiles[0]->currentSector) << " sector.\"\n";
    else
        cout << "CRO: \"Bandit, bandit - " << names << " confirmed hostile.\"\n";
    string list = "";
    for (int i = 0; i < count; i++)
        list += (i > 0 ? ", " : "") + hostiles[i]->callsign;
    cout << "CRO: \"" << list << ", vector to Holding Delta, interceptors engaged.\"\n";
    for (int i = 0; i < count; i++)
        cout << hostiles[i]->callsign << ": \"Tally, breaking off.\"\n";
}

// ---------------------------------------------------------------
// helpers
// ---------------------------------------------------------------

// adds a flight to list + hash + BST + AVL + queue/heap
bool GameEngine::registerFlight(Flight* f)
{
    f->callsign = toUpperText(f->callsign);
    int sector = airspace->findSector(f->currentSector);
    if (sector == -1)
        sector = airspace->indexOf("Control Tower");
    if (sector == -1)
        sector = 0;
    f->currentSector = airspace->getName(sector);
    int runway = airspace->findSector(f->assignedRunway);
    if (runway == -1)
    {
        Route nearest = router->findNearestRunway(sector, nullptr);
        runway = nearest.found ? nearest.nodes[nearest.length - 1] : sector;
    }
    f->assignedRunway = airspace->getName(runway);

    if (!registry->addFlight(f))
    {
        cout << "Warning: callsign " << f->callsign << " already exists, flight not added.\n";
        delete f;
        return false;
    }
    if (f->pilotName == "")
        f->pilotName = registry->pilotOf(f->callsign);
    if (f->arrivalTick <= 0)
        f->arrivalTick = tick;
    f->normalSinceTick = tick;
    manifest->insert(f);
    flightIndex->insert(f);
    computeRoute(f);
    syncDispatch(f);
    return true;
}

void GameEngine::removeFlightEverywhere(Flight* f)
{
    string callsign = f->callsign;
    if (f->inQueue)
        dispatch->removeFromQueue(f);
    if (f->inHeap)
        dispatch->removeFromHeap(f);
    manifest->remove(callsign);
    flightIndex->remove(callsign);
    registry->removeFlight(callsign);   // this one deletes the flight
}

// puts the flight in the right waiting line (or none if it is already cleared)
void GameEngine::syncDispatch(Flight* f)
{
    if (f->inQueue)
        dispatch->removeFromQueue(f);
    if (f->inHeap)
        dispatch->removeFromHeap(f);
    if (f->cleared)
        return;
    if (f->priorityLevel <= PRIORITY_MECHANICAL)
        dispatch->insertEmergency(f);
    else
        dispatch->enqueueNormal(f);
}

bool GameEngine::computeRoute(Flight* f)
{
    int source = airspace->indexOf(f->currentSector);
    int target = airspace->indexOf(f->assignedRunway);
    f->routeLength = 0;
    f->routePos = 0;
    f->edgeProgress = 0;
    if (source == -1 || target == -1)
        return false;
    if (source == target)
    {
        f->route[0] = source;
        f->routeLength = 1;
        return true;
    }
    Route r = router->findFastestRoute(source, target);
    if (!r.found)
        return false;
    for (int i = 0; i < r.length && i < MAX_ROUTE; i++)
        f->route[i] = r.nodes[i];
    f->routeLength = r.length;
    return true;
}

int GameEngine::askSector(const string& prompt)
{
    string input = readLine(prompt);
    return airspace->findSector(input);
}

// returns -1 if the text is not a runway
int GameEngine::askRunway(const string& prompt)
{
    string input = readLine(prompt);
    int index = airspace->findSector(input);
    if (index == -1 || !airspace->isRunway(index))
        return -1;
    return index;
}

bool GameEngine::isEmergencyRunway(int index)
{
    string list = rules.emergencyRunways;
    string parts[10];
    int count = splitLine(list, ',', parts, 10);
    if (count > 10)
        count = 10;
    for (int i = 0; i < count; i++)
    {
        if (parts[i] != "" && airspace->findSector(parts[i]) == index)
            return true;
    }
    return false;
}

// caller must delete[] the result
bool* GameEngine::emergencyRunwayMask()
{
    int n = airspace->getSectorCount();
    bool* mask = new bool[n];
    for (int i = 0; i < n; i++)
        mask[i] = isEmergencyRunway(i);
    return mask;
}

// every credibility change goes through here so it is always printed the same way
void GameEngine::changeCredibility(int delta)
{
    if (delta < 0 && towerDegraded)
        delta -= 5;
    credibility += delta;
    if (credibility > rules.maxCredibility)
        credibility = rules.maxCredibility;
    if (credibility < 0)
        credibility = 0;
    // same format as the sample output, e.g. "Credibility +2 -> 102."
    cout << "Credibility " << signedText(delta) << " -> " << credibility << ".\n";
    if (credibility <= 0 && !gameOver)
        endGame(false, "Credibility reached zero");
}

void GameEngine::wrongCommand(const string& message)
{
    cout << "Error: " << message << "\n";
    changeCredibility(-rules.wrongCommandPenalty);
}

void GameEngine::declareEmergency(Flight* f, int type, int window, const string& actor)
{
    f->emergencyType = type;
    f->emergencyActive = true;
    f->emergencyStartTick = tick;
    f->emergencyWindow = window;
    f->threatActor = actor;
    f->priorityLevel = type;
    if (type == PRIORITY_FUEL)
    {
        // keep at least enough fuel to reach the closest runway, otherwise it can not be saved
        Route nearest = router->findNearestRunway(airspace->indexOf(f->currentSector), nullptr);
        if (nearest.found && nearest.totalCost + 1 > window)
            window = nearest.totalCost + 1;
        f->emergencyWindow = window;
        if (f->fuelRemaining > window)
            f->fuelRemaining = window;
    }
    syncDispatch(f);
    history->logCommand(tick, "ALERT", f->callsign, priorityName(type) + " declared");
}

void GameEngine::returnToNormalFlow(Flight* f)
{
    f->emergencyActive = false;
    f->emergencyType = 0;
    f->threatActor = "";
    f->priorityLevel = PRIORITY_NORMAL;
    f->normalSinceTick = tick;
    syncDispatch(f);
}

FlightState GameEngine::captureState(Flight* f)
{
    FlightState s;
    s.runway = f->assignedRunway;
    s.priority = f->priorityLevel;
    s.sector = f->currentSector;
    s.cleared = f->cleared;
    s.emergencyActive = f->emergencyActive;
    s.emergencyType = f->emergencyType;
    s.emergencyStart = f->emergencyStartTick;
    s.emergencyWindow = f->emergencyWindow;
    s.normalSince = f->normalSinceTick;
    return s;
}

void GameEngine::applyState(Flight* f, const FlightState& s)
{
    bool sectorChanged = (f->currentSector != s.sector);
    bool runwayChanged = (f->assignedRunway != s.runway);
    f->assignedRunway = s.runway;
    f->priorityLevel = s.priority;
    f->currentSector = s.sector;
    f->cleared = s.cleared;
    f->emergencyActive = s.emergencyActive;
    f->emergencyType = s.emergencyType;
    f->emergencyStartTick = s.emergencyStart;
    f->emergencyWindow = s.emergencyWindow;
    f->normalSinceTick = s.normalSince;
    if (sectorChanged || runwayChanged)
        computeRoute(f);
    syncDispatch(f);
}

Snapshot* GameEngine::makeSnapshot(Flight* f, const string& command, int group)
{
    Snapshot* s = new Snapshot();
    s->groupId = group;
    s->command = command;
    s->target = f->callsign;
    s->isCyber = false;
    s->state = captureState(f);
    return s;
}

// called by CommandHistory::undo for every snapshot of the last command
bool GameEngine::restoreSnapshot(const Snapshot& saved)
{
    if (saved.isCyber)
    {
        CyberAlert* alert = findCyberAlert(saved.target, false);
        if (alert == nullptr)
            return false;
        alert->active = saved.cyberActive;
        refreshTowerStatus();
        cout << "  Cyber alert on " << alert->sector << " is " << (alert->active ? "ACTIVE again" : "countered") << ".\n";
    }
    else
    {
        Flight* f = registry->findFlight(saved.target);
        if (f == nullptr)
        {
            cout << "  " << saved.target << " is no longer in the airspace, nothing to restore.\n";
            return false;
        }
        applyState(f, saved.state);
        cout << "  " << f->callsign << " restored: runway " << shortName(f->assignedRunway) << ", priority "
             << priorityName(f->priorityLevel) << ", sector " << f->currentSector << ", "
             << (f->cleared ? "cleared" : "not cleared") << (f->emergencyActive ? ", emergency ACTIVE" : "") << ".\n";
    }
    if (saved.credDelta != 0)
    {
        credibility -= saved.credDelta;
        if (credibility < 0)
            credibility = 0;
        if (credibility > rules.maxCredibility)
            credibility = rules.maxCredibility;
        cout << "  Credibility " << signedText(-saved.credDelta) << " -> " << credibility << " (gain taken back).\n";
    }
    resolvedCount -= saved.resolvedDelta;
    warCounteredCount -= saved.warDelta;
    return true;
}

CyberAlert* GameEngine::findCyberAlert(const string& sector, bool activeOnly)
{
    for (CyberAlert* a = cyberList; a != nullptr; a = a->next)
    {
        if (equalsIgnoreCase(a->sector, sector) && (!activeOnly || a->active))
            return a;
    }
    return nullptr;
}

void GameEngine::refreshTowerStatus()
{
    towerDegraded = false;
    for (CyberAlert* a = cyberList; a != nullptr; a = a->next)
        if (a->active && a->towerDegraded)
            towerDegraded = true;
}

// routing commands cost 2 actions while the tower is degraded
bool GameEngine::isRoutingOption(int choice)
{
    return choice == 6 || choice == 7 || choice == 8 || choice == 20;
}
