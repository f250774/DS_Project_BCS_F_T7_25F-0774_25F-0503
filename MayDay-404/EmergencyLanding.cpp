#include "EmergencyLanding.h"
#include "Utils.h"
#include <iostream>

EmergencyLanding::EmergencyLanding(int startCapacity)
{
    if (startCapacity < 4)
        startCapacity = 4;
    queueCapacity = startCapacity;
    queueArray = new Flight*[queueCapacity];
    queueFront = 0;
    queueCount = 0;

    heapCapacity = startCapacity;
    heapArray = new Flight*[heapCapacity];
    heapSize = 0;
}

EmergencyLanding::~EmergencyLanding()
{
    // flights belong to the registry, we only delete our arrays
    delete[] queueArray;
    delete[] heapArray;
}

// two field compare: priority first, then who arrived earlier
bool EmergencyLanding::comesBefore(Flight* a, Flight* b)
{
    if (a->priorityLevel != b->priorityLevel)
        return a->priorityLevel < b->priorityLevel;
    if (a->arrivalTick != b->arrivalTick)
        return a->arrivalTick < b->arrivalTick;
    return a->callsign < b->callsign;
}

// ---------------- queue ----------------

void EmergencyLanding::growQueue()
{
    int newCapacity = queueCapacity * 2;
    Flight** bigger = new Flight*[newCapacity];
    for (int i = 0; i < queueCount; i++)
        bigger[i] = queueArray[(queueFront + i) % queueCapacity];
    delete[] queueArray;
    queueArray = bigger;
    queueCapacity = newCapacity;
    queueFront = 0;
}

void EmergencyLanding::enqueueNormal(Flight* flight)
{
    if (flight == nullptr || flight->inQueue)
        return;
    if (queueCount == queueCapacity)
        growQueue();
    int rear = (queueFront + queueCount) % queueCapacity;
    queueArray[rear] = flight;
    queueCount++;
    flight->inQueue = true;
}

Flight* EmergencyLanding::dequeueNormal()
{
    if (queueCount == 0)
        return nullptr;
    Flight* f = queueArray[queueFront];
    queueFront = (queueFront + 1) % queueCapacity;
    queueCount--;
    f->inQueue = false;
    return f;
}

Flight* EmergencyLanding::frontNormal() const
{
    if (queueCount == 0)
        return nullptr;
    return queueArray[queueFront];
}

bool EmergencyLanding::isEmptyNormal() const
{
    return queueCount == 0;
}

// takes a flight out of the middle of the queue by rotating it once
bool EmergencyLanding::removeFromQueue(Flight* flight)
{
    bool found = false;
    int total = queueCount;
    for (int i = 0; i < total; i++)
    {
        Flight* f = queueArray[queueFront];
        queueFront = (queueFront + 1) % queueCapacity;
        queueCount--;
        if (f == flight && !found)
        {
            found = true;
            continue;
        }
        queueArray[(queueFront + queueCount) % queueCapacity] = f;
        queueCount++;
    }
    if (found)
        flight->inQueue = false;
    return found;
}

void EmergencyLanding::displayNormalQueue() const
{
    cout << "\nNORMAL LANDING QUEUE (FIFO) - " << queueCount << " flight(s)\n";
    if (queueCount == 0)
    {
        cout << "  (empty)\n";
        return;
    }
    for (int i = 0; i < queueCount; i++)
    {
        Flight* f = queueArray[(queueFront + i) % queueCapacity];
        cout << "  " << (i + 1) << ". " << padRight(f->callsign, 9) << padRight(f->aircraftType, 16)
             << "arrived tick " << padRight(intToText(f->arrivalTick), 4) << "-> " << shortName(f->assignedRunway);
        if (i == 0)
            cout << "   <- front";
        cout << "\n";
    }
}

int EmergencyLanding::normalCount() const
{
    return queueCount;
}

// ---------------- heap ----------------

void EmergencyLanding::growHeap()
{
    int newCapacity = heapCapacity * 2;
    Flight** bigger = new Flight*[newCapacity];
    for (int i = 0; i < heapSize; i++)
        bigger[i] = heapArray[i];
    delete[] heapArray;
    heapArray = bigger;
    heapCapacity = newCapacity;
}

void EmergencyLanding::heapifyUp(int index)
{
    while (index > 0)
    {
        int parent = (index - 1) / 2;
        if (comesBefore(heapArray[index], heapArray[parent]))
        {
            Flight* temp = heapArray[index];
            heapArray[index] = heapArray[parent];
            heapArray[parent] = temp;
            index = parent;
        }
        else
        {
            break;
        }
    }
}

void EmergencyLanding::heapifyDown(Flight** arr, int size, int index)
{
    while (true)
    {
        int left = 2 * index + 1;
        int right = 2 * index + 2;
        int smallest = index;
        if (left < size && comesBefore(arr[left], arr[smallest]))
            smallest = left;
        if (right < size && comesBefore(arr[right], arr[smallest]))
            smallest = right;
        if (smallest == index)
            break;
        Flight* temp = arr[index];
        arr[index] = arr[smallest];
        arr[smallest] = temp;
        index = smallest;
    }
}

void EmergencyLanding::insertEmergency(Flight* flight)
{
    if (flight == nullptr || flight->inHeap)
        return;
    if (heapSize == heapCapacity)
        growHeap();
    heapArray[heapSize] = flight;
    heapSize++;
    heapifyUp(heapSize - 1);
    flight->inHeap = true;
}

Flight* EmergencyLanding::extractMin()
{
    if (heapSize == 0)
        return nullptr;
    Flight* top = heapArray[0];
    heapSize--;
    heapArray[0] = heapArray[heapSize];
    heapifyDown(heapArray, heapSize, 0);
    top->inHeap = false;
    return top;
}

Flight* EmergencyLanding::peekMin() const
{
    if (heapSize == 0)
        return nullptr;
    return heapArray[0];
}

bool EmergencyLanding::isEmptyHeap() const
{
    return heapSize == 0;
}

// used when an emergency is resolved or the priority changes
bool EmergencyLanding::removeFromHeap(Flight* flight)
{
    int index = -1;
    for (int i = 0; i < heapSize; i++)
    {
        if (heapArray[i] == flight)
        {
            index = i;
            break;
        }
    }
    if (index == -1)
        return false;

    heapSize--;
    if (index != heapSize)
    {
        heapArray[index] = heapArray[heapSize];
        heapifyDown(heapArray, heapSize, index);
        heapifyUp(index);
    }
    flight->inHeap = false;
    return true;
}

void EmergencyLanding::displayHeap() const
{
    cout << "\nEMERGENCY MIN-HEAP - " << heapSize << " flight(s)\n";
    if (heapSize == 0)
    {
        cout << "  (empty)\n";
        return;
    }
    cout << "  Heap array: ";
    for (int i = 0; i < heapSize; i++)
        cout << "[" << i << "] " << heapArray[i]->callsign << "(P" << heapArray[i]->priorityLevel << ")  ";
    cout << "\n  Dispatch order:\n";

    // copy the heap and pop from the copy so the real heap is not changed
    Flight** copy = new Flight*[heapSize];
    for (int i = 0; i < heapSize; i++)
        copy[i] = heapArray[i];
    int size = heapSize;
    int rank = 1;
    while (size > 0)
    {
        Flight* f = copy[0];
        size--;
        copy[0] = copy[size];
        heapifyDown(copy, size, 0);
        cout << "  " << rank << ". " << padRight(f->callsign, 9) << padRight(priorityName(f->priorityLevel), 11)
             << "(level " << f->priorityLevel << ")  arrived tick " << f->arrivalTick << "\n";
        rank++;
    }
    delete[] copy;
}

int EmergencyLanding::emergencyCount() const
{
    return heapSize;
}

Flight* EmergencyLanding::processNextLanding(bool& fromHeap)
{
    fromHeap = false;
    if (!isEmptyNormal())
        return dequeueNormal();
    if (!isEmptyHeap())
    {
        fromHeap = true;
        return extractMin();
    }
    return nullptr;
}
