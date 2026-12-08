/* Copyright (C) Steve Rabin, 2000.
 * All rights reserved worldwide.
 *
 * This software is provided "as is" without express or implied
 * warranties. You may freely copy and compile this source into
 * applications you distribute provided that the copyright text
 * below is included in the resulting source code, for example:
 * "Portions Copyright (C) Steve Rabin, 2000"
 */
#include "custom_time.h"
#include<chrono>

auto globalStartTime = std::chrono::steady_clock::now();
float currentTime = -1.0f;
float timeLastTick = -1.0f;

void InitTime() noexcept {
    globalStartTime = std::chrono::steady_clock::now();
    currentTime = 0.0f;
    timeLastTick = 0.001f;
}

float GetElapsedTime() noexcept { return (timeLastTick); }

float GetExactTime() noexcept { 
    const std::chrono::duration<float> result = std::chrono::steady_clock::now() - globalStartTime;
    return result.count();
}

void MarkTimeThisTick() noexcept {
    const auto newTime = GetExactTime();
    timeLastTick = newTime - currentTime;
    currentTime = newTime;
    if (timeLastTick <= 0.0f) {
        timeLastTick = 0.001f;
    }
}
