#define _CRT_SECURE_NO_WARNINGS //TODO: let compiler change the c style to c++ (?

#include "profile.h"
#include "custom_time.h"
#include <iostream>
#include <string>

#include <cassert> 
#include <cstdio> 
#include <cstring> 
struct ProfileSample { //TODO: default initialize
    bool valid;                    // Whether this data is valid
    unsigned int instances; // # of times ProfileBegin called
    int openCount;              // # of times ProfileBegin w/o ProfileEnd
    char szName[256]; //TODO: change it to string              // Name of sample
    float startTime;               // The current open profile start time
    float accumulator;             // All samples this frame added together
    float fChildrenSampleTime; //TODO: rename      // Time taken by all children
    unsigned int parentsNum;       // Number of profile parents
} ;

struct ProfileSampleHistory {
    bool valid;      // Whether the data is valid
    char szName[256]; // Name of the sample
    float ave;       // Average time per frame (percentage)
    float min;       // Minimum time per frame (percentage)
    float max;       // Maximum time per frame (percentage)
} ;
#define NUM_PROFILE_SAMPLES 50
ProfileSample g_samples[NUM_PROFILE_SAMPLES]; //TODO: use vector
ProfileSampleHistory g_history[NUM_PROFILE_SAMPLES];
float g_startProfile = 0.0f;
float g_endProfile = 0.0f;
std::string textBox = "";
void Init(void){
    unsigned int i;

    for(i = 0; i < NUM_PROFILE_SAMPLES; i++){ //TODO: for_range, unchecked operation
        g_samples[i].valid = false;
        g_history[i].valid = false;
    }

    g_startProfile = GetExactTime();
}
void ProfileBegin(const char* name){
    unsigned int i = 0;

    while(i < NUM_PROFILE_SAMPLES && g_samples[i].valid == true){//TODO: unchecked operation
        if(strcmp(g_samples[i].szName, name) == 0){ //TODO: array to pointer, use std::string
          // Found the sample
            g_samples[i].openCount++;
            g_samples[i].instances++;
            g_samples[i].startTime = GetExactTime();
            assert(g_samples[i].openCount == 1); // max 1 open at once
            return;
        }
        i++;
    }

    if(i >= NUM_PROFILE_SAMPLES){
        assert(!"Exceeded Max Available Profile Samples");
        return;
    }

    strcpy(g_samples[i].szName, name);
    g_samples[i].valid = true;
    g_samples[i].openCount = 1;
    g_samples[i].instances = 1;
    g_samples[i].accumulator = 0.0f;
    g_samples[i].startTime = GetExactTime();
    g_samples[i].fChildrenSampleTime = 0.0f;
}
void ProfileEnd(const char* name){
    unsigned int i = 0;
    unsigned int numParents = 0;

    while(i < NUM_PROFILE_SAMPLES && g_samples[i].valid == true){ //TODO: with if, it's a find_if loop
        if(strcmp(g_samples[i].szName, name) == 0){ // Found the sample
            unsigned int inner = 0;
            int parent = -1;
            float fEndTime = GetExactTime(); //TODO: use const
            g_samples[i].openCount--;

            // Count all parents and find the immediate parent
            while(g_samples[inner].valid == true){
                if(g_samples[inner].openCount >
                    0){ // Found a parent (any open profiles are parents)
                    // TODO: extraction or lambda
                    numParents++;
                    if(parent < 0){ // Replace invalid parent (index)
                        parent = inner;
                    } else if(g_samples[inner].startTime >=
                        g_samples[parent] //TODO: for comparison, use for_each and lambda, try algorithm
                        .startTime){ // Replace with more immediate parent
                        parent = inner;
                    }
                }
                inner++;
            }

            // Remember the current number of parents of the sample
            g_samples[i].parentsNum = numParents;

            if(parent >= 0){ // Record this time in fChildrenSampleTime (add it in)
                g_samples[parent].fChildrenSampleTime +=
                    fEndTime - g_samples[i].startTime;
            }

            // Save sample time in accumulator
            g_samples[i].accumulator += fEndTime - g_samples[i].startTime;
            return;
        }
        i++;
    }
}
void DumpOutputToBuffer(void){
    unsigned int i = 0;

    g_endProfile = GetExactTime();

    textBox.clear();

    textBox.append("  Ave :   Min :   Max :   # : Profile Name\n");
    textBox.append("--------------------------------------------\n");

    while(i < NUM_PROFILE_SAMPLES && g_samples[i].valid == true){ //TODO: dont know but looks wierd
        unsigned int indent = 0;
        float sampleTime, percentTime, aveTime, minTime, maxTime; //TODO: plenty of uninitialized value in one row
        char line[256], name[256], indentedName[256]; 
        char ave[16], min[16], max[16], num[16]; //TODO: remove this, use std::format

        if(g_samples[i].openCount < 0){
            assert(!"ProfileEnd() called without a ProfileBegin()");
        } else if(g_samples[i].openCount > 0){
            assert(!"ProfileBegin() called without a ProfileEnd()");
        }

        sampleTime = g_samples[i].accumulator - g_samples[i].fChildrenSampleTime;
        percentTime = (sampleTime / (g_endProfile - g_startProfile)) * 100.0f;

        aveTime = minTime = maxTime = percentTime;

        // Add new measurement into the history and get the ave, min, and max
        StoreInHistory(g_samples[i].szName, percentTime);
        GetFromHistory(g_samples[i].szName, &aveTime, &minTime, &maxTime);

        // Format the data
        sprintf(ave, "%3.1f", aveTime);
        sprintf(min, "%3.1f", minTime);
        sprintf(max, "%3.1f", maxTime);
        sprintf(num, "%3d", g_samples[i].instances);

        strcpy(indentedName, g_samples[i].szName);
        for(indent = 0; indent < g_samples[i].parentsNum; indent++){
            sprintf(name, "   %s", indentedName);
            strcpy(indentedName, name);
        }

        sprintf(line, "%5s : %5s : %5s : %3s : %s\n", ave, min, max, num,
            indentedName); //TODO: std::format ??? {:5.1f}
        textBox.append(line); // Send the line to text buffer
        i++;
    }

    { // Reset samples for next frame
        unsigned int i;
        for(i = 0; i < NUM_PROFILE_SAMPLES; i++){ //TODO: for_range
            g_samples[i].valid = false;
        }
        g_startProfile = GetExactTime();
    }
}
void StoreInHistory(const char* name, float percent){
    unsigned int i = 0;
    float oldRatio;
    float newRatio = 0.8f * GetElapsedTime();
    if(newRatio > 1.0f){
        newRatio = 1.0f;
    }
    oldRatio = 1.0f - newRatio;

    while(i < NUM_PROFILE_SAMPLES && g_history[i].valid == true){
        if(strcmp(g_history[i].szName, name) == 0){ // Found the sample
            g_history[i].ave = (g_history[i].ave * oldRatio) + (percent * newRatio);
            if(percent < g_history[i].min){
                g_history[i].min = percent;
            } else{
                g_history[i].min =
                    (g_history[i].min * oldRatio) + (percent * newRatio);
            }

            if(g_history[i].min < 0.0f){
                g_history[i].min = 0.0f;
            }

            if(percent > g_history[i].max){
                g_history[i].max = percent;
            } else{
                g_history[i].max =
                    (g_history[i].max * oldRatio) + (percent * newRatio);
            }
            return;
        }
        i++;
    }

    if(i < NUM_PROFILE_SAMPLES){ // Add to history
        strcpy(g_history[i].szName, name);
        g_history[i].valid = true;
        g_history[i].ave = g_history[i].min = g_history[i].max = percent;
    } else{
        assert(!"Exceeded Max Available Profile Samples!");
    }
}
void GetFromHistory(const char* name, float* ave, float* min,
    float* max){
    unsigned int i = 0;
    while(i < NUM_PROFILE_SAMPLES && g_history[i].valid == true){
        if(strcmp(g_history[i].szName, name) == 0){ // Found the sample
            *ave = g_history[i].ave;
            *min = g_history[i].min;
            *max = g_history[i].max;
            return;
        }
        i++;
    }
    *ave = *min = *max = 0.0f;
}
void Draw(void){
    if(!textBox.empty()){
        std::cout << textBox << "\n";
    }
}