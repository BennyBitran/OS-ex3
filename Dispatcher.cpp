#include "Dispatcher.h"
#include <iostream>
#include <string>

using namespace std;

Dispatcher::Dispatcher(vector<BoundedBuffer*>* prodQueues, BoundedBuffer* s, BoundedBuffer* n, BoundedBuffer* w)
    : producerQueues(prodQueues), sQueue(s), nQueue(n), wQueue(w) {
    //initialize number of producers
    this->numProducers = prodQueues->size();
}

void Dispatcher::dispatch() {
    int doneCount = 0;
    //track which producers are finished
    vector<bool> producerFinished(numProducers, false);
    //while we still have at least one producer that is not done
    while (doneCount < numProducers) {
        //round robin over all producers
        for (int i = 0; i < numProducers; ++i) {
            
            //check if i'th producer has finished
            if (producerFinished[i]) {
                continue;
            }

            //check if buffer is empty to avoid blocking the dispatcher
            if (producerQueues->at(i)->isEmpty()) {
                continue;
            }
            //pop message from the i'th producer 
            string msg = producerQueues->at(i)->remove();
            //check if producer is done
            if (msg == "DONE") {
                //mark producer as finished
                producerFinished[i] = true;
                doneCount++;
            } 
            else {
                //find the article type and forward to the correct co-editor queue
                if (msg.find("SPORTS") != string::npos) {
                    sQueue->insert(msg);
                } 
                else if (msg.find("NEWS") != string::npos) {
                    nQueue->insert(msg);
                } 
                else if (msg.find("WEATHER") != string::npos) {
                    wQueue->insert(msg);
                }
                else {
                    //this is probably an error, not sure how to handle
                }
            }
        }
    }

    //when all producers are done, send "DONE" to all co-editors
    sQueue->insert("DONE");
    nQueue->insert("DONE");
    wQueue->insert("DONE");
}