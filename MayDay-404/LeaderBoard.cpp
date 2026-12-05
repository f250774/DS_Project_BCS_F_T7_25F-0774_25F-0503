#include "LeaderBoard.h"
#include "Utils.h"
#include <iostream>
#include <fstream>

LeaderBoard::LeaderBoard(const string& fileName)
{
    leaderboardFile = fileName;
}

bool LeaderBoard::fileExists(const string& filename)
{
    ifstream file(filename.c_str());
    return file.is_open();
}

// counts non empty lines without the header
int LeaderBoard::countDataLines(const string& filename)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
        return -1;
    string line;
    int count = 0;
    bool first = true;
    while (getline(file, line))
    {
        if (trimText(line) == "")
            continue;
        if (first)
        {
            first = false;
            if (containsChar(line, '|') && !(line[0] >= '0' && line[0] <= '9'))
                continue;   // looks like a header
        }
        count++;
    }
    return count;
}

// Callsign|Type|Airline|From|To|Passengers|Fuel|CurrentSector|AssignedRunway|Priority|ArrivalTick
// flights with arrival tick 0 go straight to the registry, later ones wait in the scheduled list
int LeaderBoard::loadFlights(const string& filename, Registration& registry, FlightNode*& scheduled)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "Error: could not open " << filename << "\n";
        return 0;
    }
    string line;
    int lineNumber = 0;
    int loaded = 0;
    FlightNode* scheduledTail = nullptr;
    while (getline(file, line))
    {
        lineNumber++;
        line = trimText(line);
        if (line == "" || startsWithIgnoreCase(line, "Callsign"))
            continue;

        string parts[11];
        int fields = splitLine(line, '|', parts, 11);
        int passengers = 0, fuel = 0, priority = 0, arrival = 0;
        if (fields != 11 || parts[0] == "" || !parseInt(parts[5], passengers) || !parseInt(parts[6], fuel) ||
            !parseInt(parts[9], priority) || !parseInt(parts[10], arrival) || priority < 1 || priority > 9 ||
            fuel < 0 || passengers < 0)
        {
            cout << "Warning: " << filename << " line " << lineNumber << " has a bad format, skipped.\n";
            continue;
        }

        Flight* f = new Flight();
        f->callsign = toUpperText(parts[0]);
        f->aircraftType = parts[1];
        f->airline = parts[2];
        f->origin = parts[3];
        f->destination = parts[4];
        f->passengerCount = passengers;
        f->fuelRemaining = fuel;
        f->currentSector = parts[7];
        f->assignedRunway = parts[8];
        f->priorityLevel = priority;
        f->arrivalTick = arrival;
        f->hostile = containsText(f->airline, "NullAir") || priority == PRIORITY_WAR;

        if (arrival <= 0)
        {
            if (!registry.addFlight(f))
            {
                cout << "Warning: duplicate callsign " << f->callsign << " in " << filename << ", skipped.\n";
                delete f;
                continue;
            }
        }
        else
        {
            FlightNode* node = new FlightNode(f);
            if (scheduled == nullptr)
                scheduled = node;
            else
            {
                scheduledTail = scheduled;
                while (scheduledTail->next != nullptr)
                    scheduledTail = scheduledTail->next;
                scheduledTail->next = node;
            }
        }
        loaded++;
    }
    return loaded;
}

// EmployeeID|Name|Role|AssignedCallsign
int LeaderBoard::loadCrew(const string& filename, Registration& registry)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "Error: could not open " << filename << "\n";
        return 0;
    }
    string line;
    int lineNumber = 0;
    int loaded = 0;
    while (getline(file, line))
    {
        lineNumber++;
        line = trimText(line);
        if (line == "" || startsWithIgnoreCase(line, "EmployeeID"))
            continue;
        string parts[4];
        if (splitLine(line, '|', parts, 4) != 4 || parts[0] == "" || parts[1] == "")
        {
            cout << "Warning: " << filename << " line " << lineNumber << " has a bad format, skipped.\n";
            continue;
        }
        Crew crew;
        crew.employeeID = parts[0];
        crew.name = parts[1];
        crew.role = parts[2];
        crew.assignedCallsign = toUpperText(parts[3]);
        registry.addCrew(crew);
        loaded++;
    }
    return loaded;
}

// From|To|WeightTicks
int LeaderBoard::loadAirspace(const string& filename, SpaceGraph& graph)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "Error: could not open " << filename << "\n";
        return 0;
    }
    string line;
    int lineNumber = 0;
    int loaded = 0;
    while (getline(file, line))
    {
        lineNumber++;
        line = trimText(line);
        if (line == "" || startsWithIgnoreCase(line, "From|"))
            continue;
        string parts[3];
        int weight = 0;
        if (splitLine(line, '|', parts, 3) != 3 || !parseInt(parts[2], weight) || weight <= 0 ||
            !graph.addCorridor(parts[0], parts[1], weight))
        {
            cout << "Warning: " << filename << " line " << lineNumber << " has a bad format, skipped.\n";
            continue;
        }
        loaded++;
    }
    return loaded;
}

// Tick|EventType|Target, kept sorted by tick in a linked list
int LeaderBoard::loadScenario(const string& filename, ScenarioEvent*& head)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "Error: could not open " << filename << "\n";
        return 0;
    }
    string line;
    int lineNumber = 0;
    int loaded = 0;
    while (getline(file, line))
    {
        lineNumber++;
        line = trimText(line);
        if (line == "" || startsWithIgnoreCase(line, "Tick|"))
            continue;
        string parts[3];
        int tick = 0;
        if (splitLine(line, '|', parts, 3) != 3 || !parseInt(parts[0], tick) || tick < 0 || parts[1] == "")
        {
            cout << "Warning: " << filename << " line " << lineNumber << " has a bad format, skipped.\n";
            continue;
        }
        ScenarioEvent* e = new ScenarioEvent;
        e->tick = tick;
        e->eventType = parts[1];
        e->target = parts[2];
        e->next = nullptr;

        // sorted insert (same tick keeps file order)
        if (head == nullptr || tick < head->tick)
        {
            e->next = head;
            head = e;
        }
        else
        {
            ScenarioEvent* current = head;
            while (current->next != nullptr && current->next->tick <= tick)
                current = current->next;
            e->next = current->next;
            current->next = e;
        }
        loaded++;
    }
    return loaded;
}

// "Key = Value" lines. a broken value keeps its default
bool LeaderBoard::loadRules(const string& filename, GameRules& rules)
{
    rules.setDefaults();
    ifstream file(filename.c_str());
    if (!file.is_open())
    {
        cout << "Warning: " << filename << " not found, default rules are used.\n";
        return false;
    }
    string line;
    int lineNumber = 0;
    bool allGood = true;
    while (getline(file, line))
    {
        lineNumber++;
        line = trimText(line);
        if (line == "")
            continue;
        size_t eq = line.find('=');
        if (eq == string::npos)
        {
            cout << "Warning: " << filename << " line " << lineNumber << " is corrupt, ignored.\n";
            allGood = false;
            continue;
        }
        string key = toLowerText(trimText(line.substr(0, eq)));
        string value = trimText(line.substr(eq + 1));
        int number = 0;
        bool isNumber = parseInt(value, number) && number >= 0;

        int* target = nullptr;
        if (key == "max ticks") target = &rules.maxTicks;
        else if (key == "starting credibility") target = &rules.startingCredibility;
        else if (key == "max credibility") target = &rules.maxCredibility;
        else if (key == "actions per turn") target = &rules.actionsPerTurn;
        else if (key == "wrong command penalty") target = &rules.wrongCommandPenalty;
        else if (key == "failed hijack penalty") target = &rules.failedHijackPenalty;
        else if (key == "failed cyber penalty") target = &rules.failedCyberPenalty;
        else if (key == "non emergency runway penalty") target = &rules.nonEmergencyRunwayPenalty;
        else if (key == "crash penalty") target = &rules.crashPenalty;
        else if (key == "medical casualty penalty") target = &rules.medicalCasualtyPenalty;
        else if (key == "hijack counter gain") target = &rules.hijackCounterGain;
        else if (key == "cyber counter gain") target = &rules.cyberCounterGain;
        else if (key == "war counter gain") target = &rules.warCounterGain;
        else if (key == "missing found gain") target = &rules.missingFoundGain;
        else if (key == "safe landing gain") target = &rules.safeLandingGain;

        if (target != nullptr)
        {
            if (isNumber)
                *target = number;
            else
            {
                cout << "Warning: " << filename << " line " << lineNumber << " has a bad number, default kept.\n";
                allGood = false;
            }
        }
        else if (key == "emergency runways") rules.emergencyRunways = value;
        else if (key == "win condition") rules.winCondition = value;
        else if (key == "lose condition") rules.loseCondition = value;
        else
        {
            cout << "Warning: unknown rule \"" << key << "\" in " << filename << ", ignored.\n";
            allGood = false;
        }
    }

    // values that would break the game go back to default
    GameRules defaults;
    defaults.setDefaults();
    if (rules.maxTicks < 1 || rules.maxTicks > 200) rules.maxTicks = defaults.maxTicks;
    if (rules.startingCredibility < 1) rules.startingCredibility = defaults.startingCredibility;
    if (rules.maxCredibility < rules.startingCredibility) rules.maxCredibility = defaults.maxCredibility;
    if (rules.actionsPerTurn < 1 || rules.actionsPerTurn > 5) rules.actionsPerTurn = defaults.actionsPerTurn;
    return allGood;
}

// Category|Name|Motive|WindowTicks
int LeaderBoard::loadThreats(const string& filename, ThreatActor list[], int maxCount)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
        return 0;
    string line;
    int loaded = 0;
    while (getline(file, line) && loaded < maxCount)
    {
        line = trimText(line);
        if (line == "" || startsWithIgnoreCase(line, "Category|"))
            continue;
        string parts[4];
        int window = 0;
        if (splitLine(line, '|', parts, 4) != 4 || !parseInt(parts[3], window) || window < 1)
            continue;
        list[loaded].category = parts[0];
        list[loaded].name = parts[1];
        list[loaded].motive = parts[2];
        list[loaded].windowTicks = window;
        loaded++;
    }
    return loaded;
}

// FlightName|LastKnownSector|TickWindow|Credibility
int LeaderBoard::loadMissingProfiles(const string& filename, MissingProfile list[], int maxCount)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
        return 0;
    string line;
    int loaded = 0;
    while (getline(file, line) && loaded < maxCount)
    {
        line = trimText(line);
        if (line == "" || startsWithIgnoreCase(line, "FlightName|"))
            continue;
        string parts[4];
        int window = 0, cred = 0;
        if (splitLine(line, '|', parts, 4) != 4 || !parseInt(parts[2], window) || !parseInt(parts[3], cred) || window < 1)
            continue;
        list[loaded].flightName = toUpperText(parts[0]);
        list[loaded].lastKnownSector = parts[1];
        list[loaded].tickWindow = window;
        list[loaded].credibilityThreshold = cred;
        loaded++;
    }
    return loaded;
}

int LeaderBoard::loadTextLines(const string& filename, string lines[], int maxCount)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
        return 0;
    string line;
    int count = 0;
    while (getline(file, line) && count < maxCount)
    {
        if (line.length() > 0 && line[line.length() - 1] == '\r')
            line = line.substr(0, line.length() - 1);
        lines[count++] = line;
    }
    return count;
}

bool LeaderBoard::displayTextFile(const string& filename)
{
    ifstream file(filename.c_str());
    if (!file.is_open())
        return false;
    string line;
    while (getline(file, line))
    {
        if (line.length() > 0 && line[line.length() - 1] == '\r')
            line = line.substr(0, line.length() - 1);
        cout << line << "\n";
    }
    return true;
}

// #|CRO|Result|Cred|Ticks|Crash|Hijack|Breach|Date
bool LeaderBoard::saveResult(const string& commander, const string& result, int credibility, int ticks,
                             int crashes, int hijacks, int breaches)
{
    int existing = countDataLines(leaderboardFile);
    bool needHeader = (existing < 0);
    if (existing < 0)
        existing = 0;
    // file exists but is empty -> still needs the header
    if (!needHeader)
    {
        ifstream check(leaderboardFile.c_str());
        string first;
        if (!getline(check, first) || trimText(first) == "")
            needHeader = true;
    }

    ofstream file(leaderboardFile.c_str(), ios::app);
    if (!file.is_open())
    {
        cout << "Error: could not write " << leaderboardFile << "\n";
        return false;
    }
    if (needHeader)
        file << "#|CRO|Result|Cred|Ticks|Crash|Hijack|Breach|Date\n";
    file << (existing + 1) << "|" << commander << "|" << result << "|" << credibility << "|" << ticks << "|"
         << crashes << "|" << hijacks << "|" << breaches << "|" << todayDate() << "\n";
    return true;
}

// WIN above LOSE, then credibility, then ticks, then newest date, then newest entry
bool LeaderBoard::ranksHigher(const LeaderEntry& a, const LeaderEntry& b)
{
    bool aWin = equalsIgnoreCase(a.result, "WIN");
    bool bWin = equalsIgnoreCase(b.result, "WIN");
    if (aWin != bWin)
        return aWin;
    if (a.credibility != b.credibility)
        return a.credibility > b.credibility;
    if (a.ticks != b.ticks)
        return a.ticks > b.ticks;
    int da = dateKey(a.date), db = dateKey(b.date);
    if (da != db)
        return da > db;
    return a.number > b.number;
}

void LeaderBoard::displayLeaderboard()
{
    int total = countDataLines(leaderboardFile);
    if (total <= 0)
    {
        cout << "\nLeaderboard is empty. Play a game first!\n";
        return;
    }

    LeaderEntry* entries = new LeaderEntry[total];
    int count = 0;
    ifstream file(leaderboardFile.c_str());
    string line;
    while (getline(file, line) && count < total)
    {
        line = trimText(line);
        if (line == "" || line[0] == '#')
            continue;
        string parts[9];
        LeaderEntry e;
        if (splitLine(line, '|', parts, 9) != 9 || !parseInt(parts[0], e.number) || !parseInt(parts[3], e.credibility) ||
            !parseInt(parts[4], e.ticks) || !parseInt(parts[5], e.crashes) || !parseInt(parts[6], e.hijacks) ||
            !parseInt(parts[7], e.breaches))
            continue;
        e.cro = parts[1];
        e.result = toUpperText(parts[2]);
        e.date = parts[8];
        entries[count++] = e;
    }

    // insertion sort with our ranking rules
    for (int i = 1; i < count; i++)
    {
        LeaderEntry key = entries[i];
        int j = i - 1;
        while (j >= 0 && ranksHigher(key, entries[j]))
        {
            entries[j + 1] = entries[j];
            j--;
        }
        entries[j + 1] = key;
    }

    cout << "\n";
    printBorder();
    printBoxTitle("MAYDAY-404 - LEADERBOARD");
    printBorder();
    printBoxLine("  " + padRight("Rank", 5) + padRight("CRO", 15) + padRight("Result", 7) + padRight("Cred", 6) +
                 padRight("Ticks", 6) + padRight("Crash", 6) + padRight("Hijack", 7) + padRight("Breach", 7) + "Date");
    printBorder();
    for (int i = 0; i < count; i++)
    {
        printBoxLine("  " + padRight(intToText(i + 1), 5) + padRight(entries[i].cro, 15) + padRight(entries[i].result, 7) +
                     padRight(intToText(entries[i].credibility), 6) + padRight(intToText(entries[i].ticks), 6) +
                     padRight(intToText(entries[i].crashes), 6) + padRight(intToText(entries[i].hijacks), 7) +
                     padRight(intToText(entries[i].breaches), 7) + entries[i].date);
    }
    printBorder();
    delete[] entries;
}

void LeaderBoard::freeScenario(ScenarioEvent*& head)
{
    while (head != nullptr)
    {
        ScenarioEvent* next = head->next;
        delete head;
        head = next;
    }
}
