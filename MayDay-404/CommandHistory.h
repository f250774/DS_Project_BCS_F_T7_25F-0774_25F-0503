#ifndef COMMANDHISTORY_H
#define COMMANDHISTORY_H

#include <string>
using namespace std;

// one command in the doubly linked log
struct CommandEntry
{
    int tick;
    string action;
    string callsign;
    string result;
    CommandEntry* prev;
    CommandEntry* next;
};

// the parts of a flight that an undo puts back
struct FlightState
{
    string runway;
    int priority;
    string sector;
    bool cleared;
    bool emergencyActive;
    int emergencyType;
    int emergencyStart;
    int emergencyWindow;
    int normalSince;
};

// stack node, saved before a status changing command
struct Snapshot
{
    int groupId;          // one command can change more than one flight (furball)
    string command;
    string target;        // callsign, or the sector name for cyber
    bool isCyber;
    FlightState state;
    bool cyberActive;
    int credDelta;        // credibility the command gave, taken back on undo
    int resolvedDelta;
    int warDelta;
    Snapshot* next;
    Snapshot();
};

// GameEngine implements this so the history can ask it to restore things
class UndoTarget
{
public:
    virtual ~UndoTarget() {}
    virtual bool restoreSnapshot(const Snapshot& saved) = 0;
};

// Module 3: command log + undo stack
class CommandHistory
{
public:
    CommandHistory();
    ~CommandHistory();

    void logCommand(int tick, const string& action, const string& callsign, const string& result);
    int newGroup();
    void pushSnapshot(Snapshot* snapshot);
    bool undo(UndoTarget& target);
    void displayHistory(int count) const;
    void displayLastCommand() const;
    bool canUndo() const;
    string lastUndoCommand() const;
    int getCount() const;

private:
    CommandEntry* head;
    CommandEntry* tail;
    int count;
    Snapshot* top;     // linked list stack
    int stackSize;
    int groupCounter;

    Snapshot* pop();
};

#endif
