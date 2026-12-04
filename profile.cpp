#define _CRT_SECURE_NO_WARNINGS //TODO: let compiler change the c style to c++ (?) delete it after refactoring

#include "profile.h"
#include "custom_time.h"
#include <iostream>
#include <string>
#include <vector>
#include <ranges>
#include <algorithm>
#include <print>

#include <cassert> 
#include <cstdio> 
#include <cstring> 

struct ProfileSample { //TODO: default initialize
    bool valid; //TODO: dont need valid                   // Whether this data is valid
    unsigned int instances; // # of times ProfileBegin called
    int openCount;              // # of times ProfileBegin w/o ProfileEnd
    std::string szName; //TODO: change it to string, change name              // Name of sample
    float startTime;               // The current open profile start time
    float accumulator;             // All samples this frame added together
    float fChildrenSampleTime; //TODO: rename      // Time taken by all children
    unsigned int parentsNum;       // Number of profile parents
} ;

struct ProfileSampleHistory {
    bool valid; //TODO: dont need valid     // Whether the data is valid
    std::string szName; // Name of the sample
    float ave;       // Average time per frame (percentage)
    float min;       // Minimum time per frame (percentage)
    float max;       // Maximum time per frame (percentage)
} ;

#define NUM_PROFILE_SAMPLES 50
std::vector<ProfileSample> samples;
std::vector<ProfileSampleHistory> history;
float g_startProfile = 0.0f; //TODO: is it a global variable?
float g_endProfile = 0.0f;

void Init(void){
    g_startProfile = GetExactTime();
}

void ProfileBegin(const std::string& name){
    for (auto& sample : samples) {
        if (sample.szName == name) {
            sample.openCount++;
            sample.instances++;
            sample.startTime = GetExactTime();
            assert(sample.openCount == 1);
            return;
        }
    }
    samples.push_back(ProfileSample{ //TODO: constructor
        .instances = 1,
        .openCount = 1,
        .szName = name,
        .startTime = GetExactTime(),
        .accumulator = 0.0f,
        .fChildrenSampleTime = 0.0f
        });
}

void ProfileEnd(const std::string& name){ //TODO: check if it's correct
    auto result = std::ranges::find_if(samples, [&name](const ProfileSample& sample) {
        return sample.szName == name;
        });
    if (result == samples.end()) return;
    result->openCount--;
    const float endTime = GetExactTime();
    const float dif = endTime - result->startTime;

    auto parent = std::views::filter(samples, [](const ProfileSample& sample) {
        return sample.openCount > 0;
        });
    result->parentsNum = std::ranges::distance(parent);
    auto maxParentTime = std::ranges::max_element(parent, [](const ProfileSample& a, const ProfileSample& b) {
        return a.startTime < b.startTime;
        });
    if (maxParentTime != parent.end()) {
        maxParentTime->fChildrenSampleTime += dif;
    }
    result->accumulator += dif;
}

void DrawOutput(void){
    if (samples.empty()) return;

    g_endProfile = GetExactTime();
    std::println("  Ave :   Min :   Max :   # : Profile Name");
    std::println("--------------------------------------------");

    for (auto& sample : samples) {
        if (sample.openCount < 0) {
            assert(!"ProfileEnd() called without a ProfileBegin()");
        }
        else if (sample.openCount > 0) {
            assert(!"ProfileBegin() called without a ProfileEnd()");
        }
        auto sampleTime = sample.accumulator - sample.fChildrenSampleTime;
        auto percentTime = (sampleTime / (g_endProfile - g_startProfile)) * 100.0f;
        auto aveTime = percentTime;
        auto minTime = percentTime;
        auto maxTime = percentTime;
        StoreInHistory(sample.szName, percentTime);
        GetFromHistory(sample.szName, &aveTime, &minTime, &maxTime);
        
        auto indentedName = sample.szName;
        //for (auto indent = 0; indent < samples[i].parentsNum; indent++) {
        //    
        //}
        std::println("{:5.1f} : {:5.1f} : {:5.1f} : {:3} :   {}", aveTime, minTime, maxTime, sample.instances, indentedName);
    }
    std::println("");
    { // Reset samples for next frame
        g_startProfile = GetExactTime();
    }
}

void StoreInHistory(const std::string&  name, float percent){
    unsigned int i = 0;
    float oldRatio;
    float newRatio = 0.8f * GetElapsedTime();
    if(newRatio > 1.0f){
        newRatio = 1.0f;
    }
    oldRatio = 1.0f - newRatio;

    //check if it's already exist
    auto result = std::ranges::find_if(history, [&name] (const ProfileSampleHistory& history) { //TODO: make "find the same name in Profile" a function
        return history.szName == name;
        });
    if (result != history.end()) {
        result->ave = (result->ave * oldRatio) + (percent * newRatio);
        if (percent < result->min) {
            result->min = percent;
        }
        else {
            result->min = (result->min * oldRatio) + (percent * newRatio);
        }
        if (result->min < 0.0f) {
            result->min = 0.0f;
        }

        if (percent > result->max) {
            result->max = percent;
        }
        else {
            result->max =
                (result->max * oldRatio) + (percent * newRatio);
        }
    }
    else {
        history.push_back(ProfileSampleHistory{ //TODO: constructor
        .szName = name,
        .ave = percent,
        .min = percent,
        .max = percent
            });
    }
}

void GetFromHistory(const std::string& name, float* ave, float* min, float* max){ //TODO: check the pointer
    if (history.empty()) return;
    auto result = std::ranges::find_if(history, [&name](const ProfileSampleHistory& his) {
        return his.szName == name;
        });
    if (result != history.end()) {
        result->ave = *ave;
        result->min = *min;
        result->max = *max;
    }
    *ave = *min = *max = 0.0f; //TODO: declare one value in a row
}