#include "GameEngine.h"
#include "Utils.h"
#include <iostream>
#include <fstream>

// one function per menu option. returns true when the option used an action.
// wrong commands still use the action (and cost credibility)

bool GameEngine::handleChoice(int choice, bool& endTurn)
{
    endTurn = false;
    // routing needs 2 actions when the tower is degraded
    if (towerDegraded && isRoutingOption(choice) && actionsLeft < 2)
    {
        cout << "Error: Control Tower is degraded, this routing command needs 2 actions and you have "
             << actionsLeft << ". End the turn or pick another option.\n";
        return false;
    }

    switch (choice)
    {
    case 1:  return actionRegisterAircraft();
    case 2:  return actionRegisterCrew();
    case 3:  return actionSearchFlight();
    case 4:  return actionAddNormalArrival();
    case 5:  return actionAddEmergencyArrival();
    case 6:  return actionProcessNextLanding();
    case 7:  return actionClearFlight();
    case 8:  return actionRerouteFlight();
    case 9:  return actionIntercept();
    case 10: return actionEscalatePriority();
    case 11: return actionCounterCyber();
    case 12: return actionUndo();
    case 13: viewPendingArrivals(); return false;
    case 14: viewCrew(); return false;
    case 15: viewFlightRecords(); return false;
    case 16: viewAirspace(); return false;
    case 17: return actionBFS();
    case 18: return actionDFS();
    case 19: return actionSearchMissing();
    case 20: return actionFastestRoute();
    case 21: return actionMinimumCoverage();
    case 22: viewTreeHeights(); return false;
    case 23:
        endTurn = true;
        return false;
    case 24:
    {
        string answer = readLine("Exit to main menu? This counts as LOSE. (y/n): ");
        if (equalsIgnoreCase(answer, "y") || equalsIgnoreCase(answer, "yes"))
        {
            history->logCommand(tick, "EXIT", croName, "CRO left the tower");
            endGame(false, "CRO exited to main menu");
            endTurn = true;
        }
        return false;
    }
    }
    return false;
}

// [01]
bool GameEngine::actionRegisterAircraft()
{
    string callsign = toUpperText(readLine("Callsign (e.g. BB-512): "));
    if (callsign == "" || containsChar(callsign, ' ') || containsChar(callsign, '|'))
    {
        wrongCommand("callsign must not be empty or contain spaces.");
        return true;
    }
    if (registry->findFlight(callsign) != nullptr)
    {
        wrongCommand(callsign + " is already registered.");
        return true;
    }

    // aircraft types from Table 1
    const char* types[] = { "Viking DHC-8", "ATR 72", "Fighting Falcon F-16", "Boeing C-17A",
                            "Airbus A320neo", "MedEvac-1", "Hercules C-130", "MiG-21" };
    int minPax[] = { 37, 64, 1, 102, 140, 1, 1, 1 };
    int maxPax[] = { 78, 78, 2, 134, 195, 6, 92, 1 };
    cout << "Aircraft types:\n";
    for (int i = 0; i < 8; i++)
        cout << "  [" << (i + 1) << "] " << padRight(types[i], 22) << "(" << minPax[i] << "-" << maxPax[i] << " on board)\n";
    int typeChoice = 0;
    if (!parseInt(readLine("Type number: "), typeChoice) || typeChoice < 1 || typeChoice > 8)
    {
        wrongCommand("invalid aircraft type.");
        return true;
    }
    int t = typeChoice - 1;

    string airline = readLine("Airline (Enter = BlackBox): ");
    if (airline == "")
        airline = "BlackBox";
    string origin = readLine("From: ");
    string destination = readLine("To: ");
    if (origin == "" || destination == "" || containsChar(airline + origin + destination, '|'))
    {
        wrongCommand("From and To cannot be empty.");
        return true;
    }
    int passengers = 0;
    if (!parseInt(readLine("Passengers: "), passengers) || passengers < minPax[t] || passengers > maxPax[t])
    {
        wrongCommand("passengers must be between " + intToText(minPax[t]) + " and " + intToText(maxPax[t]) + " for this type.");
        return true;
    }
    int fuel = 0;
    if (!parseInt(readLine("Fuel remaining (ticks, 1-99): "), fuel) || fuel < 1 || fuel > 99)
    {
        wrongCommand("fuel must be from 1 to 99 ticks.");
        return true;
    }
    int sector = askSector("Current sector: ");
    if (sector == -1 || airspace->isRunway(sector) || airspace->isRestricted(sector))
    {
        wrongCommand("not a valid sector (runways and the Restricted Zone are not allowed).");
        return true;
    }
    int runway = askRunway("Assigned runway: ");
    if (runway == -1)
    {
        wrongCommand("non-existent runway.");
        return true;
    }
    Route route = router->findFastestRoute(sector, runway);
    if (!route.found)
    {
        wrongCommand("that runway cannot be reached from " + airspace->getName(sector) + ".");
        return true;
    }
    int priority = PRIORITY_NORMAL;
    string p = readLine("Priority 5-9 (5 Fuel, 6 Medical, 7 Weather, 8 Mechanical, 9 Normal, Enter = 9): ");
    if (p != "" && (!parseInt(p, priority) || priority < PRIORITY_FUEL || priority > PRIORITY_NORMAL))
    {
        wrongCommand("priority must be from 5 to 9. Levels 1-4 only come from events.");
        return true;
    }

    Flight* f = new Flight();
    f->callsign = callsign;
    f->aircraftType = types[t];
    f->airline = airline;
    f->origin = origin;
    f->destination = destination;
    f->passengerCount = passengers;
    f->fuelRemaining = fuel;
    f->currentSector = airspace->getName(sector);
    f->assignedRunway = airspace->getName(runway);
    f->arrivalTick = tick;
    f->pilotName = registry->assignStandbyPilot(callsign);
    if (!registerFlight(f))
    {
        wrongCommand("could not register the flight.");
        return true;
    }
    cout << "Registered " << callsign << " in list, hash table, BST and AVL";
    if (f->pilotName != "")
        cout << ". Pilot: " << f->pilotName;
    cout << ".\n";
    cout << "CRO: \"" << callsign << ", radar contact, vector " << shortName(f->assignedRunway) << ".\"\n";
    cout << callsign << ": \"Wilco, " << callsign << ".\"\n";
    if (priority != PRIORITY_NORMAL)
    {
        declareEmergency(f, priority, defaultEscalationWindow(priority), "");
        announceEmergency(f);
    }
    history->logCommand(tick, "REGISTER", callsign, string(types[t]) + " in " + shortName(f->currentSector));
    return true;
}

// [02]
bool GameEngine::actionRegisterCrew()
{
    string id = toUpperText(readLine("Employee ID (e.g. EBB70): "));
    if (id == "" || containsChar(id, ' ') || containsChar(id, '|'))
    {
        wrongCommand("employee ID cannot be empty or have spaces.");
        return true;
    }
    if (registry->crewExists(id))
    {
        wrongCommand("employee " + id + " already exists.");
        return true;
    }
    string name = readLine("Name: ");
    if (name == "" || containsChar(name, '|'))
    {
        wrongCommand("name cannot be empty.");
        return true;
    }
    cout << "Roles: [1] Pilot  [2] Co-Pilot  [3] Cabin Crew\n";
    int roleChoice = 0;
    if (!parseInt(readLine("Role: "), roleChoice) || roleChoice < 1 || roleChoice > 3)
    {
        wrongCommand("invalid role.");
        return true;
    }
    const char* roles[] = { "Pilot", "Co-Pilot", "Cabin Crew" };
    string callsign = toUpperText(readLine("Assigned callsign (or STANDBY): "));
    Flight* f = registry->findFlight(callsign);
    if (f == nullptr && callsign != "STANDBY")
    {
        wrongCommand("non-existent flight " + callsign + ".");
        return true;
    }

    Crew crew;
    crew.employeeID = id;
    crew.name = name;
    crew.role = roles[roleChoice - 1];
    crew.assignedCallsign = callsign;
    registry->addCrew(crew);
    if (f != nullptr && roleChoice == 1 && f->pilotName == "")
        f->pilotName = name;
    cout << "Crew member " << name << " (" << crew.role << ") added to " << callsign << ".\n";
    history->logCommand(tick, "CREW", callsign, "Added " + name + " as " + crew.role);
    return true;
}

// [03]
bool GameEngine::actionSearchFlight()
{
    string callsign = toUpperText(readLine("Callsign: "));
    int probes = 0;
    Flight* f = registry->findFlight(callsign, probes);
    if (f == nullptr)
    {
        cout << "Hash lookup for \"" << callsign << "\" checked " << probes << " slot(s), not found.\n";
        wrongCommand("non-existent flight " + callsign + ".");
        return true;
    }
    cout << "\n";
    printBorder();
    printBoxTitle("FLIGHT " + f->callsign);
    printBorder();
    printBoxLine("  Aircraft:    " + f->aircraftType + " (" + f->airline + ")");
    printBoxLine("  Route:       " + f->origin + " -> " + f->destination);
    printBoxLine("  Pilot:       " + (f->pilotName == "" ? string("not assigned") : f->pilotName));
    printBoxLine("  Passengers:  " + intToText(f->passengerCount) + "     Fuel: " + intToText(f->fuelRemaining) + " ticks");
    printBoxLine("  Sector:      " + f->currentSector);
    printBoxLine("  Runway:      " + f->assignedRunway + (f->cleared ? "  (cleared)" : ""));
    printBoxLine("  Priority:    " + intToText(f->priorityLevel) + " - " + priorityName(f->priorityLevel) + " (" +
                 priorityLabel(f->priorityLevel) + ")");
    printBoxLine("  Status:      " + flightStatusText(f) + "     Arrived tick " + intToText(f->arrivalTick));
    printBorder();
    cout << "  Crew:\n";
    registry->displayCrewOf(f->callsign);
    cout << "  Hash lookup: found in " << probes << " probe(s).  BST search: "
         << (manifest->search(callsign) != nullptr ? "found" : "missing") << ".  AVL search: "
         << (flightIndex->search(callsign) != nullptr ? "found" : "missing") << ".\n";
    registry->displayHashStats();
    history->logCommand(tick, "SEARCH", callsign, "Found in " + intToText(probes) + " probe(s)");
    return true;
}

// [04] for testing in the viva: a new normal arrival joins the queue
bool GameEngine::actionAddNormalArrival()
{
    Flight* f = spawnRandomFlight(PRIORITY_NORMAL, true);
    if (f == nullptr)
    {
        wrongCommand("could not create a new arrival.");
        return true;
    }
    cout << f->callsign << " added to the normal landing queue (position " << dispatch->normalCount() << ").\n";
    history->logCommand(tick, "ADD NORMAL", f->callsign, "Joined normal queue");
    return true;
}

// [05] for testing in the viva: a new emergency arrival goes into the heap
bool GameEngine::actionAddEmergencyArrival()
{
    cout << "Emergency type: [5] Fuel  [6] Medical  [7] Weather  [8] Mechanical\n";
    int type = 0;
    if (!parseInt(readLine("Type: "), type) || type < PRIORITY_FUEL || type > PRIORITY_MECHANICAL)
    {
        wrongCommand("emergency type must be 5, 6, 7 or 8.");
        return true;
    }
    Flight* f = spawnRandomFlight(type, true);
    if (f == nullptr)
    {
        wrongCommand("could not create a new arrival.");
        return true;
    }
    cout << f->callsign << " inserted into the emergency heap. Heap top is now "
         << dispatch->peekMin()->callsign << ".\n";
    history->logCommand(tick, "ADD EMERG", f->callsign, priorityName(type) + " into heap");
    return true;
}

// [06] normal queue first, if it is empty then the heap
bool GameEngine::actionProcessNextLanding()
{
    bool fromHeap = false;
    Flight* f = dispatch->processNextLanding(fromHeap);
    if (f == nullptr)
    {
        wrongCommand("no pending arrivals to process.");
        return true;
    }
    if (f->emergencyActive && f->emergencyType == PRIORITY_HIJACK)
    {
        syncDispatch(f);   // put it back
        wrongCommand(f->callsign + " is under hijack, intercept it first (option 09).");
        return true;
    }

    int source = airspace->indexOf(f->currentSector);
    int runway = airspace->indexOf(f->assignedRunway);
    Route route = router->findFastestRoute(source, runway);
    if (!route.found || !airspace->isRunway(runway))
    {
        bool* mask = (f->priorityLevel <= PRIORITY_MECHANICAL) ? emergencyRunwayMask() : nullptr;
        route = router->findNearestRunway(source, mask);
        delete[] mask;
        if (!route.found)
            route = router->findNearestRunway(source, nullptr);
        if (!route.found)
        {
            syncDispatch(f);
            wrongCommand(f->callsign + " cannot reach any runway right now.");
            return true;
        }
        runway = route.nodes[route.length - 1];
    }

    cout << "Dispatching " << f->callsign << " from the " << (fromHeap ? "emergency heap" : "normal queue")
         << " (" << priorityName(f->priorityLevel) << ").\n";
    f->assignedRunway = airspace->getName(runway);
    f->cleared = true;
    computeRoute(f);
    cout << "CRO: \"" << f->callsign << ", cleared for landing " << shortName(f->assignedRunway) << ".\"\n";
    cout << f->callsign << ": \"Wilco, cleared " << shortName(f->assignedRunway) << ", " << f->callsign << ".\"\n";
    router->printRoute(route);

    if (f->emergencyActive && f->emergencyType == PRIORITY_WAR)
    {
        // escorting the bandit down counts as handling the war event
        f->emergencyActive = false;
        f->emergencyType = 0;
        f->priorityLevel = PRIORITY_NORMAL;
        warCounteredCount++;
        resolvedCount++;
        cout << "Bandit " << f->callsign << " forced to land under escort. ";
        changeCredibility(rules.warCounterGain);
    }
    history->logCommand(tick, "PROCESS", f->callsign, "Cleared " + shortName(f->assignedRunway));
    return true;
}

// [07]
bool GameEngine::actionClearFlight()
{
    string callsign = toUpperText(readLine("Callsign: "));
    Flight* f = registry->findFlight(callsign);
    if (f == nullptr)
    {
        wrongCommand("non-existent flight " + callsign + ".");
        return true;
    }
    int runway = askRunway("Runway: ");
    if (runway == -1)
    {
        wrongCommand("non-existent runway.");
        return true;
    }
    if (f->emergencyActive && f->emergencyType == PRIORITY_HIJACK)
    {
        wrongCommand(callsign + " is under hijack. Clearing it now escalates the emergency, intercept first.");
        return true;
    }
    if (f->cleared && airspace->indexOf(f->assignedRunway) == runway)
    {
        wrongCommand(callsign + " is already cleared for " + shortName(f->assignedRunway) + ".");
        return true;
    }
    int source = airspace->indexOf(f->currentSector);
    Route route = router->findFastestRoute(source, runway);
    if (!route.found)
    {
        wrongCommand(callsign + " cannot reach " + shortName(airspace->getName(runway)) + " from " + f->currentSector + ".");
        return true;
    }
    if (route.totalCost > f->fuelRemaining)
    {
        wrongCommand(callsign + " needs " + intToText(route.totalCost) + " ticks to reach " +
                     shortName(airspace->getName(runway)) + " but has only " + intToText(f->fuelRemaining) + " tick(s) of fuel.");
        return true;
    }

    int group = history->newGroup();
    Snapshot* snap = makeSnapshot(f, "CLEAR", group);

    f->assignedRunway = airspace->getName(runway);
    f->cleared = true;
    computeRoute(f);
    syncDispatch(f);
    cout << "CRO: \"" << callsign << ", cleared for landing " << shortName(f->assignedRunway) << ".\"\n";
    cout << callsign << ": \"Wilco, cleared " << shortName(f->assignedRunway) << ", " << callsign << ".\"\n";
    cout << "Vector: ";
    for (int i = 0; i < route.length; i++)
        cout << shortName(airspace->getName(route.nodes[i])) << (i < route.length - 1 ? " -> " : "");
    cout << " (" << route.totalCost << " tick" << (route.totalCost > 1 ? "s" : "") << ")\n";

    if (f->emergencyActive && f->emergencyType == PRIORITY_WAR)
    {
        // war: clearing the bandit down to a runway under escort handles it
        f->emergencyActive = false;
        f->emergencyType = 0;
        f->priorityLevel = PRIORITY_NORMAL;
        syncDispatch(f);
        warCounteredCount++;
        resolvedCount++;
        cout << "Bandit " << callsign << " cleared out of the fight, landing under escort. ";
        int before = credibility;
        changeCredibility(rules.warCounterGain);
        snap->credDelta = credibility - before;
        snap->resolvedDelta = 1;
        snap->warDelta = 1;
    }
    else if (f->priorityLevel <= PRIORITY_MECHANICAL && !isEmergencyRunway(runway))
    {
        cout << "Note: " << shortName(f->assignedRunway) << " is not emergency-capable, landing an emergency there costs "
             << rules.nonEmergencyRunwayPenalty << " credibility.\n";
    }
    history->pushSnapshot(snap);
    history->logCommand(tick, "CLEAR", callsign, "Cleared " + shortName(f->assignedRunway));
    return true;
}

// [08]
bool GameEngine::actionRerouteFlight()
{
    string callsign = toUpperText(readLine("Callsign: "));
    Flight* f = registry->findFlight(callsign);
    if (f == nullptr)
    {
        wrongCommand("non-existent flight " + callsign + ".");
        return true;
    }
    if (f->emergencyActive && (f->emergencyType == PRIORITY_HIJACK || f->emergencyType == PRIORITY_WAR))
    {
        wrongCommand(callsign + " is a " + priorityName(f->emergencyType) + " emergency, it must be intercepted.");
        return true;
    }
    int runway = askRunway("New runway: ");
    if (runway == -1)
    {
        wrongCommand("non-existent runway.");
        return true;
    }
    if (airspace->indexOf(f->assignedRunway) == runway)
    {
        wrongCommand(callsign + " is already going to " + shortName(f->assignedRunway) + ".");
        return true;
    }
    int source = airspace->indexOf(f->currentSector);
    Route route = router->findFastestRoute(source, runway);
    if (!route.found)
    {
        wrongCommand(callsign + " cannot reach " + shortName(airspace->getName(runway)) + ".");
        return true;
    }
    if (route.totalCost > f->fuelRemaining)
    {
        wrongCommand(callsign + " does not have enough fuel for that route (" + intToText(route.totalCost) + " ticks needed).");
        return true;
    }

    int group = history->newGroup();
    Snapshot* snap = makeSnapshot(f, "REROUTE", group);
    f->assignedRunway = airspace->getName(runway);
    computeRoute(f);
    cout << "CRO: \"" << callsign << ", reroute to " << shortName(f->assignedRunway) << ", vectors follow.\"\n";
    cout << callsign << ": \"Wilco, " << shortName(f->assignedRunway) << ", " << callsign << ".\"\n";
    router->printRoute(route);
    cout << "Roger.\n";

    if (f->emergencyActive && f->emergencyType == PRIORITY_WEATHER)
    {
        cout << "Weather diversion handled for " << callsign << ".\n";
        resolvedCount++;
        snap->resolvedDelta = 1;
        returnToNormalFlow(f);
    }
    history->pushSnapshot(snap);
    history->logCommand(tick, "REROUTE", callsign, "Now going to " + shortName(f->assignedRunway));
    return true;
}

// intercepts one hijacked or war flight, the caller gives the credibility and pushes the snapshot
Snapshot* GameEngine::interceptFlight(Flight* f, int group)
{
    Snapshot* snap = makeSnapshot(f, "INTERCEPT", group);
    if (f->emergencyType == PRIORITY_WAR)
    {
        // send the bandit to the holding area and give it a runway like any other flight
        int holding = airspace->findSector("Holding Pattern Delta");
        if (holding != -1)
            f->currentSector = airspace->getName(holding);
        int source = airspace->indexOf(f->currentSector);
        Route nearest = router->findNearestRunway(source, nullptr);
        if (nearest.found)
            f->assignedRunway = airspace->getName(nearest.nodes[nearest.length - 1]);
        computeRoute(f);
        warCounteredCount++;
        snap->warDelta = 1;
    }
    returnToNormalFlow(f);
    resolvedCount++;
    snap->resolvedDelta = 1;
    history->logCommand(tick, "INTERCEPT", f->callsign, "Countered");
    return snap;
}

// [09] callsign or a sector (a sector catches every bandit there in one go)
bool GameEngine::actionIntercept()
{
    string input = readLine("Callsign or Sector: ");
    Flight* targets[20];
    int count = 0;

    Flight* f = registry->findFlight(toUpperText(input));
    if (f != nullptr)
    {
        if (!f->emergencyActive || (f->emergencyType != PRIORITY_HIJACK && f->emergencyType != PRIORITY_WAR))
        {
            wrongCommand(f->callsign + " is not hijacked or hostile, nothing to intercept.");
            return true;
        }
        targets[count++] = f;
    }
    else
    {
        int sector = airspace->findSector(input);
        if (sector == -1)
        {
            wrongCommand("\"" + input + "\" is not a flight or a sector.");
            return true;
        }
        for (FlightNode* n = registry->getHead(); n != nullptr && count < 20; n = n->next)
        {
            Flight* t = n->data;
            if (t->emergencyActive && airspace->indexOf(t->currentSector) == sector &&
                (t->emergencyType == PRIORITY_WAR || t->emergencyType == PRIORITY_HIJACK))
                targets[count++] = t;
        }
        if (count == 0)
        {
            wrongCommand("no hijacked or hostile aircraft in " + airspace->getName(sector) + ".");
            return true;
        }
    }

    int group = history->newGroup();
    Snapshot* snaps[20];
    int hijacks = 0, wars = 0;
    string warNames = "";
    for (int i = 0; i < count; i++)
    {
        if (targets[i]->emergencyType == PRIORITY_WAR)
        {
            warNames += (wars > 0 ? ", " : "") + targets[i]->callsign;
            wars++;
        }
        else
            hijacks++;
        snaps[i] = interceptFlight(targets[i], group);
    }

    // messages and credibility like the sample output
    int before = credibility;
    if (hijacks > 0)
    {
        cout << "Intercept team dispatched. HIJACK countered.\n";
        for (int i = 0; i < hijacks; i++)
            changeCredibility(rules.hijackCounterGain);
    }
    if (wars > 1)
        cout << (wars == 2 ? "Both" : "All " + intToText(wars)) << " hostiles intercepted in one action. FURBALL countered.\n";
    else if (wars == 1)
        cout << "Bandit " << warNames << " intercepted and vectored to Holding Delta.\n";
    if (wars > 0)
        changeCredibility(rules.warCounterGain);   // one war gain for the whole action

    snaps[0]->credDelta = credibility - before;
    for (int i = 0; i < count; i++)
        history->pushSnapshot(snaps[i]);
    return true;
}

// [10]
bool GameEngine::actionEscalatePriority()
{
    string callsign = toUpperText(readLine("Callsign: "));
    Flight* f = registry->findFlight(callsign);
    if (f == nullptr)
    {
        wrongCommand("non-existent flight " + callsign + ".");
        return true;
    }
    if (f->cleared)
    {
        wrongCommand(callsign + " is already cleared, it is not waiting in the queue/heap.");
        return true;
    }
    int level = 0;
    if (!parseInt(readLine("New priority (5 Fuel, 6 Medical, 7 Weather, 8 Mechanical): "), level) ||
        level < PRIORITY_FUEL || level > PRIORITY_MECHANICAL)
    {
        wrongCommand("priority must be 5 to 8 (levels 1-4 only come from events).");
        return true;
    }
    if (level >= f->priorityLevel)
    {
        wrongCommand("escalation must make the flight more urgent (current level " + intToText(f->priorityLevel) + ").");
        return true;
    }
    int group = history->newGroup();
    history->pushSnapshot(makeSnapshot(f, "ESCALATE", group));
    int old = f->priorityLevel;
    f->priorityLevel = level;
    syncDispatch(f);
    cout << callsign << " escalated from " << priorityName(old) << " (" << old << ") to " << priorityName(level)
         << " (" << level << "). Moved to the emergency heap.\n";
    history->logCommand(tick, "ESCALATE", callsign, priorityName(old) + " -> " + priorityName(level));
    return true;
}

// [11]
bool GameEngine::actionCounterCyber()
{
    string input = readLine("Sector: ");
    int sector = airspace->findSector(input);
    if (sector == -1)
    {
        wrongCommand("non-existent sector \"" + input + "\".");
        return true;
    }
    CyberAlert* alert = findCyberAlert(airspace->getName(sector), true);
    if (alert == nullptr)
    {
        wrongCommand("no active cyber alert on " + airspace->getName(sector) + ".");
        return true;
    }
    Snapshot* snap = new Snapshot();
    snap->groupId = history->newGroup();
    snap->command = "COUNTER";
    snap->target = alert->sector;
    snap->isCyber = true;
    snap->cyberActive = true;

    cout << "CRO: \"Counter-cyber protocol engaged on " << shortName(alert->sector) << ".\"\n";
    alert->active = false;
    refreshTowerStatus();
    resolvedCount++;
    snap->resolvedDelta = 1;
    int before = credibility;
    cout << "Alert resolved. ";
    changeCredibility(rules.cyberCounterGain);
    snap->credDelta = credibility - before;
    if (alert->corridorDisabled)
        cout << "Note: the corridor already lost stays down for the rest of the shift.\n";
    history->pushSnapshot(snap);
    history->logCommand(tick, "COUNTER", alert->sector, "Cyber alert countered");
    return true;
}

// [12]
bool GameEngine::actionUndo()
{
    history->displayHistory(5);
    if (!history->canUndo())
    {
        wrongCommand("nothing to undo.");
        return true;
    }
    string what = history->lastUndoCommand();
    cout << "Undoing: " << what << "\n";
    if (!history->undo(*this))
    {
        wrongCommand("could not undo " + what + ".");
        return true;
    }
    history->logCommand(tick, "UNDO", what, "Previous state restored");
    return true;
}

// [13] free
void GameEngine::viewPendingArrivals()
{
    dispatch->displayNormalQueue();
    dispatch->displayHeap();
    cout << "\nMISSING FLIGHTS (separate list)\n";
    bool any = false;
    for (MissingFlight* m = missingList; m != nullptr; m = m->next)
    {
        cout << "  " << padRight(m->flightName, 8) << padRight(m->lastKnownSector, 24);
        if (m->resolved)
            cout << "LOCATED\n";
        else
            cout << ticksLeftText(m->tickWindow - (tick - m->spawnTick)) << ", needs Cred >= " << m->credibilityThreshold << "\n";
        any = true;
    }
    if (!any)
        cout << "  (none)\n";
    cout << "\nCYBER ALERTS\n";
    any = false;
    for (CyberAlert* a = cyberList; a != nullptr; a = a->next)
    {
        cout << "  " << padRight(a->sector, 24) << padRight(a->actor, 14);
        if (!a->active)
            cout << "COUNTERED";
        else
            cout << "ACTIVE" << (a->corridorDisabled ? ", corridor lost" : "") << (a->towerDegraded ? ", tower degraded" : "");
        cout << "\n";
        any = true;
    }
    if (!any)
        cout << "  (none)\n";
}

// [14] free
void GameEngine::viewCrew()
{
    registry->displayAllCrew();
}

// [15] free
void GameEngine::viewFlightRecords()
{
    registry->displayAllFlights();
    manifest->inorderTraversal();
    string prefix = readLine("\nShow manifest flights starting with (e.g. BB, Enter to skip): ");
    if (prefix != "")
        manifest->displayByPrefix(prefix);
}

// [16] free
void GameEngine::viewAirspace()
{
    airspace->displayAdjacencyList();
    airspace->displayAdjacencyMatrix();
    airspace->displayDisabledCorridors();
}

// [17]
bool GameEngine::actionBFS()
{
    string input = readLine("Source sector (Enter = Control Tower): ");
    if (input == "")
        input = "Control Tower";
    int source = airspace->findSector(input);
    if (source == -1)
    {
        wrongCommand("non-existent sector \"" + input + "\".");
        return true;
    }
    int visited = radar->bfsFrom(source);
    int tower = airspace->indexOf("Control Tower");
    if (tower != -1)
        radar->sectorsWithinHops(tower, 2);
    history->logCommand(tick, "BFS", shortName(airspace->getName(source)), intToText(visited) + " vertices swept");
    return true;
}

// [18]
bool GameEngine::actionDFS()
{
    string input = readLine("Source sector: ");
    int source = airspace->findSector(input);
    if (source == -1)
    {
        wrongCommand("non-existent sector \"" + input + "\".");
        return true;
    }
    radar->dfsFrom(source);

    string targetText = readLine("Check if reachable from here (e.g. Runway 27, Enter to skip): ");
    if (targetText != "")
    {
        int target = airspace->findSector(targetText);
        if (target == -1)
            cout << "  " << targetText << " is not part of the airspace network, so it is NOT reachable from "
                 << airspace->getName(source) << ".\n";
        else
            cout << "  " << airspace->getName(target) << " is " << (radar->isReachable(source, target) ? "" : "NOT ")
                 << "reachable from " << airspace->getName(source) << ".\n";
    }
    // missing flights: can they drift into the Restricted Zone?
    int zone = airspace->findSector("Restricted Zone");
    for (MissingFlight* m = missingList; m != nullptr; m = m->next)
    {
        if (m->resolved || zone == -1)
            continue;
        int last = airspace->indexOf(m->lastKnownSector);
        cout << "  Path from " << m->flightName << "'s last sector (" << shortName(m->lastKnownSector)
             << ") to the Restricted Zone: " << (radar->isReachable(last, zone) ? "YES" : "NO") << "\n";
    }
    history->logCommand(tick, "DFS", shortName(airspace->getName(source)), "Sector traversal");
    return true;
}

// [19]
bool GameEngine::actionSearchMissing()
{
    bool anyMissing = false;
    for (MissingFlight* m = missingList; m != nullptr; m = m->next)
        if (!m->resolved)
            anyMissing = true;
    if (!anyMissing)
    {
        wrongCommand("no missing flights have been reported.");
        return true;
    }
    string input = readLine("Last known sector: ");
    int sector = airspace->findSector(input);
    MissingFlight* found = nullptr;
    for (MissingFlight* m = missingList; m != nullptr; m = m->next)
        if (!m->resolved && sector != -1 && airspace->indexOf(m->lastKnownSector) == sector)
            found = m;
    if (found == nullptr)
    {
        wrongCommand("no missing flight was last seen in \"" + input + "\".");
        return true;
    }
    if (credibility < found->credibilityThreshold)
    {
        wrongCommand("credibility " + intToText(credibility) + " is below the " + intToText(found->credibilityThreshold) +
                     " needed to search for " + found->flightName + ".");
        return true;
    }

    if (!radar->searchMissingFlight(found->lastKnownSector))
    {
        cout << "Search failed, no radar path to " << found->lastKnownSector << " right now.\n";
        history->logCommand(tick, "SEARCH", found->flightName, "No radar path");
        return true;
    }

    found->resolved = true;
    missingFoundCount++;
    resolvedCount++;
    cout << "Flight " << found->flightName << " located. ";
    changeCredibility(rules.missingFoundGain);
    history->logCommand(tick, "LOCATED", found->flightName, "Found in " + shortName(found->lastKnownSector));

    // found inside the Restricted Zone -> hijack-style alarm, it comes back as a hijack to intercept
    if (airspace->isRestricted(sector))
    {
        Flight* f = new Flight();
        f->callsign = found->flightName;
        f->aircraftType = "Unknown";
        f->airline = "Unknown";
        f->origin = "Unknown";
        f->destination = "BitLand";
        f->passengerCount = randomBetween(150, 239);
        f->fuelRemaining = 8;
        f->currentSector = found->lastKnownSector;
        bool* mask = emergencyRunwayMask();
        Route nearest = router->findNearestRunway(sector, mask);
        delete[] mask;
        f->assignedRunway = nearest.found ? airspace->getName(nearest.nodes[nearest.length - 1]) : "";
        f->arrivalTick = tick;
        if (registerFlight(f))
        {
            ThreatActor* actor = pickThreat("Hijack");
            declareEmergency(f, PRIORITY_HIJACK, defaultEscalationWindow(PRIORITY_HIJACK),
                             actor != nullptr ? actor->name : "Unknown group");
            cout << "\n";
            printBorder();
            printBoxLine("  *** HIJACK ALARM - RESTRICTED ZONE ***");
            printBoxLine("  " + f->callsign + " was found inside the Restricted Zone.");
            printBoxLine("  It is treated as a hijack. Intercept it (option 09).");
            printBoxLine("  WINDOW:    " + intToText(f->emergencyWindow) + " ticks");
            printBorder();
        }
    }
    return true;
}

// [20]
bool GameEngine::actionFastestRoute()
{
    string input = readLine("Source sector: ");
    int source = airspace->findSector(input);
    if (source == -1)
    {
        wrongCommand("non-existent sector \"" + input + "\".");
        return true;
    }
    string dest = readLine("Destination runway (number, or E for nearest emergency runway): ");
    Route route;
    if (equalsIgnoreCase(dest, "E"))
    {
        bool* mask = emergencyRunwayMask();
        route = router->findNearestRunway(source, mask);
        delete[] mask;
    }
    else
    {
        int runway = airspace->findSector(dest);
        if (runway == -1 || !airspace->isRunway(runway))
        {
            wrongCommand("non-existent runway \"" + dest + "\".");
            return true;
        }
        route = router->findFastestRoute(source, runway);
    }
    cout << "\nDIJKSTRA FASTEST ROUTE from " << airspace->getName(source) << "\n";
    router->printRoute(route);
    if (!route.found)
        cout << "  (a corridor may be disabled by a cyber attack)\n";
    history->logCommand(tick, "ROUTE", shortName(airspace->getName(source)),
                        route.found ? intToText(route.totalCost) + " ticks" : "No route");
    return true;
}

// [21]
bool GameEngine::actionMinimumCoverage()
{
    coverage->computeMST();
    coverage->displayMST();
    coverage->verifyConnectivity();
    history->logCommand(tick, "MST", "Airspace", "Radar coverage computed");
    return true;
}

// [22] free: live trees, then the 15 alphabetical callsigns demo from callsigns.txt
void GameEngine::viewTreeHeights()
{
    cout << "\nBST vs AVL (live flights: " << manifest->size() << ")\n";
    cout << "  BST height: " << manifest->height() << "     AVL height: " << flightIndex->height() << "\n";

    string lines[50];
    int count = files.loadTextLines("callsigns.txt", lines, 50);
    BSTflight demoBST;
    AVLflight demoAVL;
    Flight* demoFlights[50];
    int made = 0;
    for (int i = 0; i < count; i++)
    {
        string cs = toUpperText(trimText(lines[i]));
        if (cs == "" || startsWithIgnoreCase(cs, "Callsign"))
            continue;
        demoFlights[made] = new Flight();
        demoFlights[made]->callsign = cs;
        demoBST.insert(demoFlights[made]);
        demoAVL.insert(demoFlights[made]);
        made++;
    }
    if (made == 0)
    {
        cout << "  callsigns.txt not found, demo skipped.\n";
        return;
    }
    cout << "\nDemo: " << made << " callsigns from callsigns.txt inserted in this order:\n  ";
    for (int i = 0; i < made; i++)
        cout << demoFlights[i]->callsign << (i < made - 1 ? ", " : "\n");
    cout << "\n";
    printBorder();
    printBoxLine("  " + padRight("Tree", 20) + padRight("Nodes", 10) + padRight("Height", 10) + "Rotations");
    printBorder();
    printBoxLine("  " + padRight("BST (unbalanced)", 20) + padRight(intToText(demoBST.size()), 10) +
                 padRight(intToText(demoBST.height()), 10) + "-");
    printBoxLine("  " + padRight("AVL (balanced)", 20) + padRight(intToText(demoAVL.size()), 10) +
                 padRight(intToText(demoAVL.height()), 10) + intToText(demoAVL.getRotationCount()));
    printBorder();
    cout << "  Sorted input makes the BST a chain, the AVL stays logarithmic.\n";

    demoBST.destroyTree();
    demoAVL.destroyTree();
    for (int i = 0; i < made; i++)
        delete demoFlights[i];
}
