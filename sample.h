#pragma once
#include "custom_time.h"
#include<string_view>
#include<vector>
#include <algorithm>

struct Sample {
    unsigned int instances = 1; 
    int openCount = 1; 
    std::string_view name;   
    float startTime = 0.0f;     
    float accumulator = 0.0f; 
    float childrenSampleTime = 0.0f;   
    unsigned int parentsNum = 0;  

    explicit Sample(std::string_view name) noexcept : name(name), startTime(GetExactTime()) {}
};
struct TimePercent {
    float ave = 0.0f;   
    float min = 0.0f;     
    float max = 0.0f;     

    void Update(float percent, float oldRatio, float newRatio) noexcept {
        ave = (ave * oldRatio) + (percent * newRatio);
        min = percent < min ? percent : (min * oldRatio) + (percent * newRatio);
        if (min < 0.0f) {
            min = 0.0f;
        }
        max = percent > max ? percent : (max * oldRatio) + (percent * newRatio);
    }
};
struct History {
    std::string_view name; 
    TimePercent time;

    explicit History(std::string_view name, float percent) noexcept : name(name) {
        time = { percent, percent, percent };
    }
};

namespace sample {
    template <typename T>
    auto Find(std::vector<T>& vec, std::string_view name) {
        auto result = std::ranges::find_if(vec, [&name](const T& sample) {
            return sample.name == name;
            });
        return result;
    }
}