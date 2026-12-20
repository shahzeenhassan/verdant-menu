#pragma once

// Run-time state shared between hooks and the labels overlay.

#include <chrono>
#include <deque>

namespace verdant {

struct State {
    // Safe mode: set once a cheat was used during the current attempt.
    bool cheatedThisAttempt = false;

    // Noclip stats for the current attempt.
    int noclipDeaths = 0;
    int framesThisAttempt = 0;
    int framesDead = 0;
    bool diedThisFrame = false;

    // Set while a feature kills the player on purpose, so noclip lets it through.
    bool forceKill = false;

    // Held buttons for the input display: [player][button 1..3].
    bool held[2][4] = {};

    // Clicks per second: timestamps of recent presses.
    std::deque<std::chrono::steady_clock::time_point> clicks;
    int totalClicks = 0;

    // Jumps in the current attempt.
    int jumps = 0;

    // Best run this session (percent range of the longest attempt).
    float runStart = 0.f;
    float bestRunFrom = 0.f;
    float bestRunTo = 0.f;

    std::chrono::steady_clock::time_point sessionStart = std::chrono::steady_clock::now();

    static State& get() {
        static State s;
        return s;
    }

    void recordClick() {
        clicks.push_back(std::chrono::steady_clock::now());
        ++totalClicks;
    }

    int cps() {
        auto now = std::chrono::steady_clock::now();
        while (!clicks.empty() && now - clicks.front() > std::chrono::seconds(1)) clicks.pop_front();
        return static_cast<int>(clicks.size());
    }

    void resetAttempt(float startPercent) {
        cheatedThisAttempt = false;
        noclipDeaths = 0;
        framesThisAttempt = 0;
        framesDead = 0;
        jumps = 0;
        runStart = startPercent;
    }
};

} // namespace verdant
