#include "GameData.h"

void GameRules::setDefaults()
{
    maxTicks = 30;
    startingCredibility = 100;
    maxCredibility = 200;
    actionsPerTurn = 2;
    wrongCommandPenalty = 5;
    failedHijackPenalty = 20;
    failedCyberPenalty = 15;
    nonEmergencyRunwayPenalty = 10;
    crashPenalty = 50;
    medicalCasualtyPenalty = 20;
    hijackCounterGain = 20;
    cyberCounterGain = 15;
    warCounterGain = 30;
    missingFoundGain = 20;
    safeLandingGain = 2;
    emergencyRunways = "Runway 12,Runway 09";
    winCondition = "Survive All Ticks";
    loseCondition = "Crash_OR_Hijack_OR_CyberBreach_OR_WarFailure_OR_CredibilityZero";
}
