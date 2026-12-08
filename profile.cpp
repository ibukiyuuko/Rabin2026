#include "profile.h"
#include "custom_time.h"
#include "sample.h"
#include <iostream>
#include <vector>
#include <ranges>
#include <algorithm>
#include <print>
#include <cassert> 

std::vector<ProfileSample> samples;
std::vector<ProfileSampleHistory> history;

static float startProfile = 0.0f; 
static float endProfile = 0.0f;

void profile::Init() noexcept {
    startProfile = GetExactTime();
}

void profile::Begin(std::string_view name){
    auto result = sample::Find(samples, name);
    if (result != samples.end()) {
        result->openCount++;
        result->instances++;
        result->startTime = GetExactTime();
        assert(result->openCount == 1);
        return;
    }
    samples.emplace_back(name);
}

void profile::End(std::string_view name){
    auto result = sample::Find(samples, name);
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

void StoreInHistory(std::string_view  name, float percent){
    float oldRatio;
    float newRatio = 0.8f * GetElapsedTime();
    if(newRatio > 1.0f){
        newRatio = 1.0f;
    }
    oldRatio = 1.0f - newRatio;

    auto result = sample::Find(history, name);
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
        history.emplace_back(name, percent);
    }
}

TimePercent GetFromHistory(std::string_view name){ 
    auto result = sample::Find(history, name);
    if (result != history.end()) {
        return result->time;
    }
    return {};
}

void profile::DrawOutput() {
    if (samples.empty()) return;

    endProfile = GetExactTime();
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
        const auto percentTime = (sampleTime / (endProfile - startProfile)) * 100.0f;
        StoreInHistory(sample.name, percentTime);
        TimePercent percent = GetFromHistory(sample.name);

        //auto indentedName = sample.name; //TODO: fix indentation. The original output put child-samples "inside" the parent sample
        std::println("{:5.1f} : {:5.1f} : {:5.1f} : {:3} :   {}", percent.ave, percent.min, percent.max, sample.instances, sample.name);
    }
    std::println("");
    { // Reset samples for next frame
        samples.clear();
        startProfile = GetExactTime();
    }
}