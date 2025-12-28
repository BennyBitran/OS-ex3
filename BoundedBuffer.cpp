#include "BoundedBuffer.h"
#include <algorithm>

using namespace std;

//--------------CountingSemaphore Implementation----------------------
//~~~~~~~~~~~~~~~~~Barz's algorithm from 1983~~~~~~~~~~~~~~~~~~~~~
//s2 can be either 0 or 1 and it blocks threads when count is 0 so we cant down the value
CountingSemaphore::CountingSemaphore(int initValue) : value(initValue) {
    //s1 is the mutex
    sem_init(&s1, 0, 1);

    int s2_init = min(1, value);
    sem_init(&s2, 0, s2_init);
}

void CountingSemaphore::down() {
    sem_wait(&s2);
    sem_wait(&s1);
    // crtical section
    value--; 
    //up(s2) if theres any other process that tried to down(s2) (could be multiple)
    if (value > 0) {
        sem_post(&s2);  
    }
    //end of critical section
    sem_post(&s1);
}

void CountingSemaphore::up() {
    //CS
    sem_wait(&s1);
    value++;
    //if we went from 0 to 1, we should up(s2) to wake up some waiting process
    if (value == 1) {
        sem_post(&s2);
    }
    //end of CS
    sem_post(&s1);
}

CountingSemaphore::~CountingSemaphore() {
    sem_destroy(&s1);
    sem_destroy(&s2);
}

//-------------------BoundedBuffer Implementation----------------------//

BoundedBuffer::BoundedBuffer(int size) : emptySlots(size), fullSlots(0) {
    //initialize the queue binary mutex 
    sem_init(&bufferMutex, 0, 1);
}

void BoundedBuffer::insert(string s) {
    //check if theres an empty slot to insert (if not - sleep)
    emptySlots.down();
    //lock for CS
    sem_wait(&bufferMutex);
    q.push(s);
    //unlock CS
    sem_post(&bufferMutex);
    //up the full slots counting semaphore
    fullSlots.up();
}

string BoundedBuffer::remove() {
    //check for at least 1 full slot (if not - sleep)
    fullSlots.down();
    //CS
    sem_wait(&bufferMutex);
    string s = q.front();
    q.pop();
    //end of CS
    sem_post(&bufferMutex);
    //up the empty slots
    emptySlots.up();
    return s;
}

//this function is a helper for the dispacher so he wont sleep in case of full slots == 0
bool BoundedBuffer::isEmpty() {
    //lock the queue
    sem_wait(&bufferMutex);
    bool is_empty = q.empty();  //check if empty
    sem_post(&bufferMutex);     //unlock
    return is_empty; 
}


BoundedBuffer::~BoundedBuffer() {
    sem_destroy(&bufferMutex);
}