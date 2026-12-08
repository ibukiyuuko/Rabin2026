#include "profile.h"
#include "custom_time.h"
#include "sample.h"
#include <vector>
#include <ranges>
#include <algorithm>
#include <print>
#include <cassert> 

std::vector<Sample> samples;
std::vector<History> history;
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

    auto parent = std::views::filter(samples, [](const Sample& sample) {
        return sample.openCount > 0;
        });
    result->parentsNum = std::distance(parent.begin(), parent.end());
    auto maxParentTime = std::ranges::max_element(parent, [](const Sample& a, const Sample& b) {
        return a.startTime < b.startTime;
        });
    if (maxParentTime != parent.end()) {
        maxParentTime->childrenSampleTime += dif;
    }
    result->accumulator += dif;
}

void StoreInHistory(std::string_view  name, float percent){
    auto result = sample::Find(history, name);
    if (result != history.end()) {
        const float newRatio = std::min(0.8f * GetElapsedTime(), 0.0f);
        const float oldRatio = 1.0f - newRatio;
        result->time.Update(percent, oldRatio, newRatio);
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

        std::println("{:5.1f} : {:5.1f} : {:5.1f} : {:3} : {:^15}", percent.ave, percent.min, percent.max, sample.instances, sample.name);
    }
    std::println("");
    { // Reset samples for next frame
        samples.clear();
        startProfile = GetExactTime();
    }
}