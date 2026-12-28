// v1.3.0 features: No Orb Rings, Custom Icon Glow, Death Marker, Run Graph,
// CPS Graph, Session Best Popup. (Label Rainbow lives in ui/Labels.cpp.)

#include "../core/Options.hpp"
#include "../core/State.hpp"
#include "../ui/Menu.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/RingObject.hpp>
#include <imgui.h>

#include <cmath>
#include <deque>
#include <map>

using namespace geode::prelude;
using namespace verdant;

namespace verdant {
float currentPercent(PlayLayer* pl);
}

namespace {

Toggle noOrbRings("no-orb-rings", "No Orb Rings", Category::Visual, "Removes the ring effect when you hit orbs.");

Toggle customGlow("custom-glow", "Custom Icon Glow", Category::Player, "Gives your icons a glow in the color you choose.");
FloatValue glowHue("custom-glow-hue", "Hue", Category::Player, "Glow color, around the color wheel (0 red, 120 green, 240 blue).", 140.f, 0.f, 360.f, "%.0f", "custom-glow");

Toggle deathMarker("death-marker", "Death Marker", Category::Visual, "Puts a red X where you died on your last attempt.");
Toggle runGraph("label-run-graph", "Run Graph", Category::Labels, "Bar chart of your last 20 runs in this level.");
Toggle cpsGraph("label-cps-graph", "CPS Graph", Category::Labels, "Line chart of your clicks per second over the last 5 seconds.");
Toggle sessionBestPopup("session-best-popup", "Session Best Popup", Category::Visual, "Tells you when you beat your best run in this level this session.");

ccColor3B hueColor(float h) {
    float r, g, b;
    ImGui::ColorConvertHSVtoRGB(std::fmod(h, 360.f) / 360.f, 0.75f, 1.f, r, g, b);
    return { static_cast<GLubyte>(r * 255), static_cast<GLubyte>(g * 255), static_cast<GLubyte>(b * 255) };
}

// Run history per level, for the run graph and session best popup.
struct LevelRuns {
    std::deque<float> last;   // most recent last
    float best = 0.f;
};
std::map<int, LevelRuns> s_runs;

LevelRuns& runsFor(PlayLayer* pl) {
    return s_runs[pl->m_level ? pl->m_level->m_levelID.value() : 0];
}

std::deque<float> s_cpsSamples;
float s_cpsTimer = 0.f;

void drawLabels(PlayLayer* pl) {
    if (runGraph) {
        auto& runs = runsFor(pl).last;
        if (!runs.empty()) {
            std::vector<float> values(runs.begin(), runs.end());
            ImGui::TextUnformatted("Last runs");
            ImGui::PlotHistogram("##runs", values.data(), static_cast<int>(values.size()), 0, nullptr, 0.f, 100.f, ImVec2(180, 44));
        }
    }
    if (cpsGraph && !s_cpsSamples.empty()) {
        std::vector<float> values(s_cpsSamples.begin(), s_cpsSamples.end());
        float peak = 0.f;
        for (float v : values) peak = std::max(peak, v);
        ImGui::Text("CPS (peak %.0f)", peak);
        ImGui::PlotLines("##cps", values.data(), static_cast<int>(values.size()), 0, nullptr, 0.f, std::max(peak, 5.f), ImVec2(180, 40));
    }
}

$execute {
    labels::addExtra(drawLabels);
}

} // namespace

class $modify(VerdantWeek3PO, PlayerObject) {
    void spawnCircle() {
        if (noOrbRings) return;
        PlayerObject::spawnCircle();
    }
};

class $modify(VerdantWeek3Ring, RingObject) {
    void spawnCircle() {
        if (noOrbRings) return;
        RingObject::spawnCircle();
    }
};

class $modify(VerdantWeek3PL, PlayLayer) {
    struct Fields {
        bool glowApplied = false;
        bool hasDeath = false;
        CCPoint deathPos;
        CCLabelBMFont* marker = nullptr;
    };

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto* f = m_fields.self();

        // Custom glow: apply while on, undo once when turned off.
        for (auto* p : { m_player1, m_player2 }) {
            if (!p) continue;
            if (customGlow) {
                p->enableCustomGlowColor(hueColor(glowHue.get()));
                p->updateGlowColor();
            } else if (f->glowApplied) {
                p->disableCustomGlowColor();
                p->updateGlowColor();
            }
        }
        f->glowApplied = customGlow;

        if (f->marker) f->marker->setVisible(deathMarker && f->hasDeath);

        // CPS graph: one sample every 0.1 s, 5 seconds of history.
        s_cpsTimer += dt;
        if (s_cpsTimer >= 0.1f) {
            s_cpsTimer = 0.f;
            s_cpsSamples.push_back(static_cast<float>(State::get().cps()));
            if (s_cpsSamples.size() > 50) s_cpsSamples.pop_front();
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (!player || player != m_player1 || !player->m_isDead) return;

        auto* f = m_fields.self();
        f->hasDeath = true;
        f->deathPos = player->getPosition();

        if (m_isPlatformer) return;
        auto& runs = runsFor(this);
        float const run = std::max(0.f, currentPercent(this) - State::get().runStart);
        runs.last.push_back(run);
        if (runs.last.size() > 20) runs.last.pop_front();

        if (run > runs.best) {
            if (sessionBestPopup && runs.best > 0.f) {
                Notification::create(fmt::format("New session best: {:.0f}%", run), NotificationIcon::Success, 1.5f)->show();
            }
            runs.best = run;
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        auto* f = m_fields.self();
        if (!f->hasDeath || !m_objectLayer) return;

        if (!f->marker) {
            f->marker = CCLabelBMFont::create("X", "bigFont.fnt");
            f->marker->setColor({ 255, 70, 70 });
            f->marker->setScale(0.7f);
            m_objectLayer->addChild(f->marker, 1000);
        }
        f->marker->setPosition(f->deathPos);
        f->marker->setVisible(deathMarker);
    }
};
