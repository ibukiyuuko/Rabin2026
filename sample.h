#pragma once
#include "custom_time.h"
#include<string_view>
#include<vector>
#include <ranges>
#include <algorithm>

struct ProfileSample {
    unsigned int instances = 1; // # of times ProfileBegin called
    int openCount = 1;              // # of times ProfileBegin w/o ProfileEnd
    std::string_view name;              // Name of sample
    float startTime = 0.0f;               // The current open profile start time
    float accumulator = 0.0f;             // All samples this frame added together
    float childrenSampleTime = 0.0f;       // Time taken by all children
    unsigned int parentsNum = 0;       // Number of profile parents

    explicit ProfileSample(std::string_view name) noexcept : name(name), startTime(GetExactTime()) {}
};
struct TimePercent {
    float ave = 0.0f;       // Average time per frame (percentage)
    float min = 0.0f;       // Minimum time per frame (percentage)
    float max = 0.0f;       // Maximum time per frame (percentage)

    void Update(float percent, float oldRatio, float newRatio) noexcept {
        ave = (ave * oldRatio) + (percent * newRatio);
        if (percent < min) {
            min = percent;
        }
        else {
            min = (min * oldRatio) + (percent * newRatio);
        }

        if (min < 0.0f) {
            min = 0.0f;
        }
        if (percent > max) {
            max = percent;
        }
        else {
            max =
                (max * oldRatio) + (percent * newRatio);
        }
    }
};
struct ProfileSampleHistory {
    std::string_view name; // Name of the sample
    TimePercent time;

    explicit ProfileSampleHistory(std::string_view name, float percent) noexcept : name(name) {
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