#include "CommandHistory.h"
#include "Utils.h"
#include <iostream>

Snapshot::Snapshot()
{
    groupId = 0;
    isCyber = false;
    cyberActive = false;
    credDelta = 0;
    resolvedDelta = 0;
    warDelta = 0;
    next = nullptr;
    state.priority = 9;
    state.cleared = false;
    state.emergencyActive = false;
    state.emergencyType = 0;
    state.emergencyStart = 0;
    state.emergencyWindow = 0;
    state.normalSince = 0;
}

CommandHistory::CommandHistory()
{
    head = nullptr;
    tail = nullptr;
    count = 0;
    top = nullptr;
    stackSize = 0;
    groupCounter = 0;
}

CommandHistory::~CommandHistory()
{
    CommandEntry* current = head;
    while (current != nullptr)
    {
        CommandEntry* next = current->next;
        delete current;
        current = next;
    }
    while (top != nullptr)
    {
        Snapshot* next = top->next;
        delete top;
        top = next;
    }
}

// append at the end of the doubly linked list
void CommandHistory::logCommand(int tick, const string& action, const string& callsign, const string& result)
{
    CommandEntry* entry = new CommandEntry;
    entry->tick = tick;
    entry->action = action;
    entry->callsign = callsign;
    entry->result = result;
    entry->next = nullptr;
    entry->prev = tail;
    if (tail == nullptr)
        head = entry;
    else
        tail->next = entry;
    tail = entry;
    count++;
}

int CommandHistory::newGroup()
{
    groupCounter++;
    return groupCounter;
}

void CommandHistory::pushSnapshot(Snapshot* snapshot)
{
    snapshot->next = top;
    top = snapshot;
    stackSize++;
}

Snapshot* CommandHistory::pop()
{
    if (top == nullptr)
        return nullptr;
    Snapshot* s = top;
    top = top->next;
    s->next = nullptr;
    stackSize--;
    return s;
}

// pops every snapshot of the last command and asks the game to restore it
bool CommandHistory::undo(UndoTarget& target)
{
    if (top == nullptr)
        return false;
    int group = top->groupId;
    bool restoredAny = false;
    while (top != nullptr && top->groupId == group)
    {
        Snapshot* s = pop();
        if (target.restoreSnapshot(*s))
            restoredAny = true;
        delete s;
    }
    return restoredAny;
}

bool CommandHistory::canUndo() const
{
    return top != nullptr;
}

string CommandHistory::lastUndoCommand() const
{
    if (top == nullptr)
        return "";
    return top->command + " " + top->target;
}

// prints the last few commands, newest first
void CommandHistory::displayHistory(int howMany) const
{
    cout << "\nCOMMAND HISTORY (latest first)\n";
    if (tail == nullptr)
    {
        cout << "  (no commands yet)\n";
        return;
    }
    CommandEntry* current = tail;
    int shown = 0;
    while (current != nullptr && shown < howMany)
    {
        cout << "  [T" << twoDigits(current->tick) << "] " << padRight(current->action, 12)
             << padRight(current->callsign, 22) << current->result << "\n";
        current = current->prev;
        shown++;
    }
}

void CommandHistory::displayLastCommand() const
{
    if (tail == nullptr)
    {
        cout << "Last command: none\n";
        return;
    }
    cout << "Last command: [T" << twoDigits(tail->tick) << "] " << tail->action << " "
         << tail->callsign << " - " << tail->result << "\n";
}

int CommandHistory::getCount() const
{
    return count;
}
