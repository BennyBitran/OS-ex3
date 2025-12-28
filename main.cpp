#include "BoundedBuffer.h"
#include "Dispatcher.h"
#include <iostream>
#include <vector>
#include <thread>
#include <fstream>
#include <string>
#include <unistd.h>
#include <cstdlib>
#include <ctime>
#include <sstream> 

using namespace std;

struct ProducerConfig {
    int id;
    int numProducts;
    int queueSize;
};

const char* types[] = {"SPORTS", "NEWS", "WEATHER"};

//producer function: generates numProducts news products into given bounded buffer (with a given id)
void producer(int id, int numProducts, BoundedBuffer* buffer) {
    //count how many products of sports, news, weather were done
    int counter[] = {0, 0, 0}; 
    for (int i = 0; i < numProducts; i++) {
        int r = rand() % 3;
        string type = types[r];
        //generate full message: "Producer [id] [type] [amount of that type already done]"
        string message = "Producer " + to_string(id) + " " + type + " " + to_string(counter[r]++);
        //add message to the bounded buffer. (wait if full)
        buffer->insert(message);
    }
    //when finished producing, send "DONE"
    buffer->insert("DONE");
}

/*
//co-editor function: 
//    access the "raw" news message queue, and outputs the "edited" news message 
//    to the screen manager queue
*/
void coEditor(BoundedBuffer* inQueue, BoundedBuffer* outQueue) {
    while (true) {
        string msg = inQueue->remove();
        //when producers finish, dispacher send DONE, co-editor passes it forward
        if (msg == "DONE") {
            outQueue->insert("DONE");
            break;
        } else {
            //simulate work for 0.1 seconds
            usleep(100000);
            outQueue->insert(msg);
        }
    }
}

/*
//screen manager function: 
//    holds one queue that co editors push into it
//    while it didnt get 3 DONE it will keep printing to the screen the edited news messages
*/
void screenManager(BoundedBuffer* queue) {
    int doneCount = 0;
    while (doneCount < 3) {
        string msg = queue->remove();
        
        if (msg == "DONE") {
            //count DONEs
            doneCount++;
        } else {
            //print to screen the message
            cout << msg << endl;
        }
    }
    cout << "DONE" << endl;
}


int main(int argc, char* argv[]) {
    if (argc != 2) {
        cerr << "Usage: " << argv[0] << " config.txt" << endl;
        return 1;
    }
    srand(time(nullptr));
    //open config file
    ifstream file(argv[1]);
    if (!file.is_open()) {
        cerr << "Error opening file" << endl;
        return 1;
    }
    //save all producers in a vector
    vector<ProducerConfig> producers;
    int coEditorQueueSize = 0;
    string line;
    string temp;

    //------------------------- PARSE CONFIG FILE -------------------------//
    //read config file until we get to coeditor line
    while (getline(file, line)) {
        if (line.empty()) continue; 
        stringstream ss(line);  //create a string stream for each line

        //------producer line-------
        if (line.find("PRODUCER") != string::npos) {
            //format:
            // Line 1: "Producer [id]"  -> skip "producer", read id
            ProducerConfig config;
            ss >> temp >> config.id; 

            // Line 2: "[num products]" -> read num products
            getline(file, line); 
            ss.clear(); 
            ss.str(line);
            ss >> config.numProducts;

            // Line 3: "queue size = [size]" -> skip "queue", "size", "=", read size
            getline(file, line);
            ss.clear(); 
            ss.str(line);
            ss >> temp >> temp >> temp >> config.queueSize;
            producers.push_back(config);
            //end of producer block
        }
        //co editor line (meaning its the last line of configuration file)
        else if (line.find("Co-Editor") != string::npos) {
            //format:
            //"Co-Editor queue size = 17" -> Skip "Co-Editor", "queue", "size", "=", read Size
            ss >> temp >> temp >> temp >> temp >> coEditorQueueSize;
            break;  //end loop reading config file
        }
    }
    file.close();
    //------------------------- END PARSE CONFIG FILE -------------------------//

    //-------------------------LAUNCH PHASE-------------------------//
    vector<BoundedBuffer*> producerBuffers;
    for (auto& prod : producers) {
        producerBuffers.push_back(new BoundedBuffer(prod.queueSize));
    }

    //create Co-Editor Buffers
    BoundedBuffer* sQueue = new BoundedBuffer(coEditorQueueSize);
    BoundedBuffer* nQueue = new BoundedBuffer(coEditorQueueSize);
    BoundedBuffer* wQueue = new BoundedBuffer(coEditorQueueSize);
    
    //screen Manager Buffer
    BoundedBuffer* screenManagerQueue = new BoundedBuffer(coEditorQueueSize);

    /*LAUNCH PHASE: 
        here we start all threads, first screen manager, then co-editors, 
        then dispatcher, then producers so the pipeline flow will be smooth
    */

    //LAUNCH SCREEN MANAGER
    thread screenThread(screenManager, screenManagerQueue);

    //LAUNCH CO-EDITORS
    thread sEditor(coEditor, sQueue, screenManagerQueue);   //sports editor
    thread nEditor(coEditor, nQueue, screenManagerQueue);   //news editor
    thread wEditor(coEditor, wQueue, screenManagerQueue);   //weather editor

    //LAUNCH DISPATCHER
    //create dispatcher object with the producer buffers vector and co-editor buffers
    Dispatcher dispatcher(&producerBuffers, sQueue, nQueue, wQueue);
    //start dispatcher function in a new thread
    thread dispatcherThread(&Dispatcher::dispatch, &dispatcher);  

    //LAUNCH PRODUCERS
    //create vector to hold all producer threads
    vector<thread> producerThreads; 
    for (size_t i = 0; i < producers.size(); ++i) {
        //push back to thread vector the producer function with its parameters
        producerThreads.push_back(thread(producer, producers[i].id, 
            producers[i].numProducts, producerBuffers[i]));
    }
    //------------------END OF LAUNCH PHASE-----------------//

    //wait and join all threads
    for (thread& t : producerThreads) {
        t.join();
    }
    dispatcherThread.join();
    sEditor.join();
    nEditor.join();
    wEditor.join();
    screenThread.join();

    for (auto p : producerBuffers) {
        delete p;
    }
    delete sQueue;
    delete nQueue;
    delete wQueue;
    delete screenManagerQueue;

    return 0;
}

