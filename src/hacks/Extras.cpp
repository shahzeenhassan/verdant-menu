// Extra features (formerly planned for a premium edition):
// Rainbow Icons, Quick Restart, Attempt Timer, Death Tracker, Session Summary.

#include "../core/Options.hpp"
#include "../core/State.hpp"
#include "../ui/Menu.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <imgui.h>

#include <algorithm>
#include <cmath>
#include <map>

using namespace geode::prelude;
using namespace verdant;

namespace verdant {
float currentPercent(PlayLayer* pl);
}

namespace {

Toggle rainbowIcons("rainbow-icons", "Rainbow Icons", Category::Player, "your icon colors cycle through the rainbow.");
FloatValue rainbowSpeed("rainbow-speed", "Speed", Category::Player, "How fast the colors cycle.", 1.f, 0.1f, 5.f, "%.1fx", "rainbow-icons");

Toggle quickRestart("quick-restart", "Quick Restart (R)", Category::Global, "press R in a level to restart it instantly.");

Toggle attemptTimer("attempt-timer", "Attempt Timer", Category::Labels, "how long the current attempt has lasted.");
Toggle deathTracker("death-tracker", "Death Tracker", Category::Labels, "the 3 percentages where you die most in this level this session.");
Toggle sessionSummary("session-summary", "Session Summary", Category::Labels, "attempts and time spent in this level this session.");

struct LevelSession {
    int attempts = 0;
    double seconds = 0.0;
    std::map<int, int> deathsAt; // percent -> deaths
};

std::map<int, LevelSession> s_sessions; // by level ID
double s_attemptSeconds = 0.0;

LevelSession& sessionFor(PlayLayer* pl) {
    return s_sessions[pl->m_level ? pl->m_level->m_levelID.value() : 0];
}

ccColor3B hsv(float h, float s, float v) {
    float c = v * s, x = c * (1 - std::fabs(std::fmod(h / 60.f, 2.f) - 1)), m = v - c;
    float r = 0, g = 0, b = 0;
    if (h < 60) { r = c; g = x; } else if (h < 120) { r = x; g = c; } else if (h < 180) { g = c; b = x; }
    else if (h < 240) { g = x; b = c; } else if (h < 300) { r = x; b = c; } else { r = c; b = x; }
    return { static_cast<GLubyte>((r + m) * 255), static_cast<GLubyte>((g + m) * 255), static_cast<GLubyte>((b + m) * 255) };
}

void drawLabels(PlayLayer* pl) {
    auto& session = sessionFor(pl);
    if (attemptTimer) {
        ImGui::Text("Attempt: %.2fs", s_attemptSeconds);
    }
    if (sessionSummary) {
        int mins = static_cast<int>(session.seconds) / 60, secs = static_cast<int>(session.seconds) % 60;
        ImGui::Text("Session: %d attempts, %d:%02d", session.attempts, mins, secs);
    }
    if (deathTracker && !session.deathsAt.empty()) {
        std::vector<std::pair<int, int>> top(session.deathsAt.begin(), session.deathsAt.end());
        std::sort(top.begin(), top.end(), [](auto& a, auto& b) { return a.second > b.second; });
        std::string text = "Most deaths:";
        for (size_t i = 0; i < top.size() && i < 3; ++i) text += fmt::format(" {}% (x{})", top[i].first, top[i].second);
        ImGui::TextUnformatted(text.c_str());
    }
}

} // namespace

$execute {
    labels::addExtra(drawLabels);

    KeyboardInputEvent().listen([](KeyboardInputData& evt) {
        if (!quickRestart || evt.action != KeyboardInputData::Action::Press || evt.key != KEY_R) return false;
        auto* pl = PlayLayer::get();
        if (!pl || pl->m_isPaused) return false;
        if (ImGui::GetCurrentContext() && ImGui::GetIO().WantTextInput) return false;
        pl->resetLevelFromStart();
        return true;
    }).leak();
}

class $modify(VerdantExtrasPL, PlayLayer) {
    struct Fields {
        float m_hue = 0.f;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        sessionFor(this).attempts += 1;
        s_attemptSeconds = 0.0;
        return true;
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        sessionFor(this).attempts += 1;
        s_attemptSeconds = 0.0;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (!m_isPaused && m_player1 && !m_player1->m_isDead) {
            s_attemptSeconds += dt;
            sessionFor(this).seconds += dt;
        }

        if (rainbowIcons) {
            auto& hue = m_fields->m_hue;
            hue = std::fmod(hue + dt * 120.f * rainbowSpeed.get(), 360.f);
            auto c1 = hsv(hue, 0.8f, 1.f), c2 = hsv(std::fmod(hue + 180.f, 360.f), 0.8f, 1.f);
            for (auto* p : { m_player1, m_player2 }) {
                if (!p) continue;
                p->setColor(c1);
                p->setSecondColor(c2);
            }
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (player && player->m_isDead && player == m_player1) {
            sessionFor(this).deathsAt[static_cast<int>(currentPercent(this))] += 1;
        }
    }
};
