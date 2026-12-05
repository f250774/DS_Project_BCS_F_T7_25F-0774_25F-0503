#include "Flight.h"

Flight::Flight()
{
    passengerCount = 0;
    fuelRemaining = 0;
    arrivalTick = 0;
    priorityLevel = PRIORITY_NORMAL;
    cleared = false;
    hostile = false;
    emergencyType = 0;
    emergencyActive = false;
    emergencyStartTick = 0;
    emergencyWindow = 0;
    normalSinceTick = 0;
    routeLength = 0;
    routePos = 0;
    edgeProgress = 0;
    inQueue = false;
    inHeap = false;
    landingNow = false;
    for (int i = 0; i < MAX_ROUTE; i++)
        route[i] = -1;
}

string priorityName(int level)
{
    const char* names[] = { "NONE", "WAR", "HIJACK", "CYBER", "MISSING", "FUEL",
                            "MEDICAL", "WEATHER", "MECHANICAL", "NORMAL" };
    if (level < 1 || level > 9)
        return "UNKNOWN";
    return names[level];
}

string priorityLabel(int level)
{
    const char* labels[] = { "", "Military Aircraft", "Suspected Hijack", "Radar or Comm Alert",
                             "Flight lost from radar", "Declared Low Fuel", "Onboard Medical Emergency",
                             "Weather Diversion", "Engine or System Failure", "Routine Arrival" };
    if (level < 1 || level > 9)
        return "Unknown";
    return labels[level];
}

// escalation windows in ticks (Table 7)
int defaultEscalationWindow(int level)
{
    const int windows[] = { 0, 2, 3, 3, 9, 5, 4, 4, 5, 8 };
    if (level < 1 || level > 9)
        return 0;
    return windows[level];
}
