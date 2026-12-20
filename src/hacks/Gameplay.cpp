// v1.1.0 gameplay features: force platformer, trails, swap input, auto kill,
// freeze attempts, start position switcher, input display, show touches,
// kill player, instant complete.

#include "../core/Options.hpp"
#include "../core/State.hpp"
#include "../ui/Menu.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <imgui.h>

#include <algorithm>
#include <chrono>

using namespace geode::prelude;
using namespace verdant;

namespace verdant {
float currentPercent(PlayLayer* pl);
}

namespace {

constexpr auto P = Category::Player;
constexpr auto Pr = Category::Practice;

Toggle forcePlatformer("force-platformer", "Force Platformer", P, "Plays every level in platformer mode. Takes effect when a level starts.", true);
Toggle solidWave("solid-wave-trail", "Solid Wave Trail", P, "Draws the wave trail as a solid color.");
Toggle noTrail("no-trail", "No Trail", P, "Hides the trail behind your icon.");
Toggle swapInput("swap-player-input", "Swap Player Input", P, "In dual mode, your player 1 controls move player 2 and the other way round.");

Toggle autoKill("auto-kill", "Auto Kill", P, "Kills you automatically at the percentage below.");
FloatValue autoKillAt("auto-kill-percent", "At %", P, "Percentage to die at.", 50.f, 0.f, 100.f, "%.1f%%", "auto-kill");

Toggle freezeAttempts("freeze-attempts", "Freeze Attempts", Pr, "The attempt counter stops going up.");

Toggle startPosSwitcher("startpos-switcher", "StartPos Switcher", Pr,
    "Press Left / Right in a level to jump between start positions. Uses safe mode.", true);

Toggle inputDisplay("input-display", "Input Display", Category::Labels, "Shows which buttons are held.");
Toggle showTouches("show-touches", "Show Touches", Category::Visual, "Draws a circle where you click or tap.");

// ---- helpers ----

void killPlayer(PlayLayer* pl) {
    if (!pl || !pl->m_player1 || pl->m_player1->m_isDead || pl->m_hasCompletedLevel) return;
    auto& s = State::get();
    s.forceKill = true;
    pl->destroyPlayer(pl->m_player1, nullptr);
    s.forceKill = false;
}

// Start positions sorted left to right; index -1 means the level's start.
std::vector<StartPosObject*> startPositions(PlayLayer* pl) {
    std::vector<StartPosObject*> out;
    if (!pl->m_startPosObjects) return out;
    for (auto* obj : CCArrayExt<StartPosObject*>(pl->m_startPosObjects)) out.push_back(obj);
    std::sort(out.begin(), out.end(), [](auto* a, auto* b) { return a->getPositionX() < b->getPositionX(); });
    return out;
}

void switchStartPos(int direction) {
    auto* pl = PlayLayer::get();
    if (!pl || !startPosSwitcher || pl->m_isPaused) return;
    auto list = startPositions(pl);
    if (list.empty()) return;

    int index = -1;
    for (size_t i = 0; i < list.size(); ++i) {
        if (list[i] == pl->m_startPosObject) index = static_cast<int>(i);
    }
    int const count = static_cast<int>(list.size()) + 1; // + level start
    index = ((index + 1 + direction) % count + count) % count - 1;

    State::get().cheatedThisAttempt = true;
    pl->m_isTestMode = true;
    pl->m_startPosObject = index >= 0 ? list[index] : nullptr;
    pl->resetLevelFromStart();
    pl->startMusic();
}

Action prevStartPos("startpos-prev", "Previous Start Position", Pr, "Go to the previous start position.", [] { switchStartPos(-1); }, "startpos-switcher");
Action nextStartPos("startpos-next", "Next Start Position", Pr, "Go to the next start position.", [] { switchStartPos(1); }, "startpos-switcher");

Action killAction("kill-player", "Kill Player", Category::Utility, "Kills the player right away.", [] { killPlayer(PlayLayer::get()); });

Action instantComplete("instant-complete", "Instant Complete", Category::Utility, "Finishes the level right away. Uses safe mode.", [] {
    auto* pl = PlayLayer::get();
    if (!pl || pl->m_hasCompletedLevel || pl->m_levelEndAnimationStarted) return;
    State::get().cheatedThisAttempt = true;
    pl->m_isTestMode = true;
    pl->levelComplete();
});

// ---- touches ----

struct Touch {
    ImVec2 pos;
    std::chrono::steady_clock::time_point at;
};
std::vector<Touch> s_touches;

void drawOverlay(PlayLayer*) {
    auto& s = State::get();
    if (inputDisplay) {
        auto key = [&](int player, int button, char const* name) {
            bool on = s.held[player][button];
            ImGui::SameLine();
            ImGui::TextColored(on ? ImVec4(.4f, .95f, .55f, 1.f) : ImVec4(.5f, .5f, .5f, .8f), "%s", name);
        };
        ImGui::TextUnformatted("P1");
        key(0, 2, "<"); key(0, 1, "^"); key(0, 3, ">");
        ImGui::SameLine(); ImGui::TextUnformatted("  P2");
        key(1, 2, "<"); key(1, 1, "^"); key(1, 3, ">");
    }

    if (!s_touches.empty()) {
        auto now = std::chrono::steady_clock::now();
        auto* draw = ImGui::GetForegroundDrawList();
        std::erase_if(s_touches, [&](Touch const& t) { return now - t.at > std::chrono::milliseconds(400); });
        for (auto& t : s_touches) {
            float age = std::chrono::duration<float>(now - t.at).count() / 0.4f;
            int alpha = static_cast<int>(255 * (1.f - age));
            draw->AddCircle(t.pos, 14.f + 10.f * age, IM_COL32(92, 214, 140, alpha), 0, 3.f);
        }
    }
}

$execute {
    labels::addExtra(drawOverlay);

    KeyboardInputEvent().listen([](KeyboardInputData& evt) {
        if (!startPosSwitcher || evt.action != KeyboardInputData::Action::Press) return false;
        if (evt.key != KEY_Left && evt.key != KEY_Right) return false;
        auto* pl = PlayLayer::get();
        if (!pl || pl->m_isPaused || pl->m_isPlatformer) return false; // arrows move you in platformer
        if (ImGui::GetCurrentContext() && ImGui::GetIO().WantTextInput) return false;
        switchStartPos(evt.key == KEY_Left ? -1 : 1);
        return true;
    }).leak();
}

} // namespace

class $modify(VerdantGameplayBGL, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        if (typeinfo_cast<PlayLayer*>(this)) {
            if (swapInput && m_gameState.m_isDualMode) isPlayer1 = !isPlayer1;
            if (button >= 1 && button <= 3) State::get().held[isPlayer1 ? 0 : 1][button] = down;
            if (down && showTouches && ImGui::GetCurrentContext()) {
                s_touches.push_back({ ImGui::GetIO().MousePos, std::chrono::steady_clock::now() });
            }
        }
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }
};

class $modify(VerdantGameplayPL, PlayLayer) {
    struct Fields {
        bool solidApplied = false;
        bool trailHidden = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        if (forcePlatformer && !m_isPlatformer) {
            m_isPlatformer = true;
            if (m_player1) m_player1->togglePlatformerMode(true);
            if (m_player2) m_player2->togglePlatformerMode(true);
            if (m_uiLayer) m_uiLayer->togglePlatformerMode(true);
        }
        std::fill(&State::get().held[0][0], &State::get().held[0][0] + 8, false);
        return true;
    }

    void updateAttempts() {
        if (!freezeAttempts) return PlayLayer::updateAttempts();
        int const before = m_attempts;
        PlayLayer::updateAttempts();
        m_attempts = before;
        if (m_attemptLabel) m_attemptLabel->setString(fmt::format("Attempt {}", before).c_str());
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        // Only touch the trails while a feature is on, and undo once when it
        // is turned off, so GD's own settings apply otherwise.
        auto* f = m_fields.self();
        bool const restoreSolid = !solidWave && f->solidApplied;
        bool const restoreTrail = !noTrail && f->trailHidden;
        for (auto* p : { m_player1, m_player2 }) {
            if (!p) continue;
            if (p->m_waveTrail && (solidWave || restoreSolid)) p->m_waveTrail->m_isSolid = solidWave;
            if (p->m_regularTrail && (noTrail || restoreTrail)) p->m_regularTrail->setVisible(!noTrail);
        }
        f->solidApplied = solidWave;
        f->trailHidden = noTrail;

        if (autoKill && !m_isPlatformer && currentPercent(this) >= autoKillAt.get()) {
            killPlayer(this);
        }
    }
};
