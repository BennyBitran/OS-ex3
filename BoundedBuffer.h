#ifndef BOUNDED_BUFFER_H
#define BOUNDED_BUFFER_H

#include <queue>
#include <string>
#include <semaphore.h>

using namespace std;

class CountingSemaphore {
private:
    sem_t s1;      //binary semaphore (mutex on the queue)
    sem_t s2;      //second binary semaphore 
    int value;      //counter

public:
    CountingSemaphore(int initValue);
    ~CountingSemaphore();

    void down();
    void up();
};


class BoundedBuffer {
private:
    queue<string> q;
    CountingSemaphore emptySlots;
    CountingSemaphore fullSlots;
    sem_t bufferMutex;

public:
    BoundedBuffer(int size);
    ~BoundedBuffer();

    void insert(string s);

    string remove();

    bool isEmpty();
};

#endif