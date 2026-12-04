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

struct ProfileSample { 
    unsigned int instances = 1; // # of times ProfileBegin called
    int openCount = 1;              // # of times ProfileBegin w/o ProfileEnd
    std::string name;              // Name of sample
    float startTime = 0.0f;               // The current open profile start time
    float accumulator = 0.0f;             // All samples this frame added together
    float childrenSampleTime = 0.0f;       // Time taken by all children
    unsigned int parentsNum = 0;       // Number of profile parents
};
struct TimePercent {
    float ave = 0.0;       // Average time per frame (percentage)
    float min = 0.0;       // Minimum time per frame (percentage)
    float max = 0.0;       // Maximum time per frame (percentage)
};
struct ProfileSampleHistory {
    std::string name = ""; // Name of the sample
    TimePercent time;
};

std::vector<ProfileSample> samples;
std::vector<ProfileSampleHistory> history;
float g_startProfile = 0.0f; 
float g_endProfile = 0.0f;

void Init(void){
    g_startProfile = GetExactTime();
}

void ProfileBegin(const std::string& name){
    for (auto& sample : samples) {
        if (sample.name == name) {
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
        .name = name,
        .startTime = GetExactTime(),
        .accumulator = 0.0f,
        .childrenSampleTime = 0.0f
        });
}

void ProfileEnd(const std::string& name){
    auto result = std::ranges::find_if(samples, [&name](const ProfileSample& sample) {
        return sample.name == name;
        });
    if (result == samples.end()) return;
    result->openCount--;
    const float endTime = GetExactTime();
    const float dif = endTime - result->startTime;

    auto parent = std::views::filter(samples, [](const ProfileSample& sample) {
        return sample.openCount > 0;
        });
#pragma warning(suppress : 26472) //change __int64 to unsigned int
    result->parentsNum = static_cast<unsigned int>(std::ranges::distance(parent));
    auto maxParentTime = std::ranges::max_element(parent, [](const ProfileSample& a, const ProfileSample& b) {
        return a.startTime < b.startTime;
        });
    if (maxParentTime != parent.end()) {
        maxParentTime->childrenSampleTime += dif;
    }
    result->accumulator += dif;
}

void StoreInHistory(const std::string&  name, float percent){
    float oldRatio;
    float newRatio = 0.8f * GetElapsedTime();
    if(newRatio > 1.0f){
        newRatio = 1.0f;
    }
    oldRatio = 1.0f - newRatio;

    //check if it's already exist
    auto result = std::ranges::find_if(history, [&name] (const ProfileSampleHistory& his) { //TODO: make "find the same name in Profile" a function
        return his.name == name;
        });
    if (result != history.end()) {
        result->time.ave = (result->time.ave * oldRatio) + (percent * newRatio);
        if (percent < result->time.min) {
            result->time.min = percent;
        }
        else {
            result->time.min = (result->time.min * oldRatio) + (percent * newRatio);
        }

        if (result->time.min < 0.0f) {
            result->time.min = 0.0f;
        }

        if (percent > result->time.max) {
            result->time.max = percent;
        }
        else {
            result->time.max =
                (result->time.max * oldRatio) + (percent * newRatio);
        }
    }
    else {
        history.push_back(ProfileSampleHistory{ //TODO: constructor
        .name = name,
        .time = {
            .ave = percent,
            .min = percent,
            .max = percent
            }
            });
    }
}

void GetFromHistory(const std::string& name, TimePercent& time){ 
    if (history.empty()) return;
    auto result = std::ranges::find_if(history, [&name](const ProfileSampleHistory& his) {
        return his.name == name;
        });
    if (result != history.end()) {
        result->time = time;
        return;
    }
    time = { 0.0f, 0.0f, 0.0f };
}

void DrawOutput(void) {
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
        const auto sampleTime = sample.accumulator - sample.childrenSampleTime;
        const auto percentTime = (sampleTime / (g_endProfile - g_startProfile)) * 100.0f;
        TimePercent percent = { percentTime ,percentTime ,percentTime };
        StoreInHistory(sample.name, percentTime);
        GetFromHistory(sample.name, percent);

        auto indentedName = sample.name;
        std::println("{:5.1f} : {:5.1f} : {:5.1f} : {:3} :   {}", percent.ave, percent.min, percent.max, sample.instances, indentedName);
    }
    std::println("");
    { // Reset samples for next frame
        samples.clear();
        g_startProfile = GetExactTime();
    }
}