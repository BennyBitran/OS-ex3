#ifndef DISPATCHER_H
#define DISPATCHER_H

#include "BoundedBuffer.h"
#include <vector>
#include <string>

using namespace std;

class Dispatcher {
private:
    //hold a pointer to a vector of the producer's bounded buffers (input queues) (also pointers)
    vector<BoundedBuffer*>* producerQueues;
    
    //hold pointers to the co-editor queues (Output)
    BoundedBuffer* sQueue;
    BoundedBuffer* nQueue;
    BoundedBuffer* wQueue;

    int numProducers;

public:
    //constructor
    Dispatcher(std::vector<BoundedBuffer*>* prodQueues, BoundedBuffer* s, BoundedBuffer* n, BoundedBuffer* w);

    //main loop of the dispatcher
    void dispatch();
};

#endif