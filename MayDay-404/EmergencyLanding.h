#ifndef EMERGENCYLANDING_H
#define EMERGENCYLANDING_H

#include "Flight.h"

// Module 2: normal arrivals in a circular array queue,
// emergencies in an array based min-heap
class EmergencyLanding
{
public:
    EmergencyLanding(int startCapacity = 16);
    ~EmergencyLanding();

    // queue
    void enqueueNormal(Flight* flight);
    Flight* dequeueNormal();
    Flight* frontNormal() const;
    bool isEmptyNormal() const;
    void displayNormalQueue() const;
    bool removeFromQueue(Flight* flight);

    // heap
    void insertEmergency(Flight* flight);
    Flight* extractMin();
    Flight* peekMin() const;
    bool isEmptyHeap() const;
    void displayHeap() const;
    bool removeFromHeap(Flight* flight);

    // queue first, otherwise heap
    Flight* processNextLanding(bool& fromHeap);

    int normalCount() const;
    int emergencyCount() const;

private:
    Flight** queueArray;
    int queueCapacity;
    int queueFront;
    int queueCount;

    Flight** heapArray;
    int heapCapacity;
    int heapSize;

    void growQueue();
    void growHeap();
    void heapifyUp(int index);
    static void heapifyDown(Flight** arr, int size, int index);
    static bool comesBefore(Flight* a, Flight* b);
};

#endif
