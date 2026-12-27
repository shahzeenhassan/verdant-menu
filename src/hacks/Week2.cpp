// v1.2.0 features: No Glow, Mute Sound Effects, Hide Practice Buttons,
// Practice Auto-Checkpoints, Level Stats and Gravity labels.
// (Speedhack Hotkeys lives in Display.cpp, next to the speedhack.)

#include "../core/Options.hpp"
#include "../ui/Menu.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/FMODAudioEngine.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <imgui.h>

using namespace geode::prelude;
using namespace verdant;

namespace {

Toggle noGlow("no-glow", "No Glow", Category::Optimize, "Hides the glow around objects, for more FPS. Takes effect when a level loads.");
Toggle muteSfx("mute-sfx", "Mute Sound Effects", Category::Player, "Silences sound effects (orbs, coins, menu clicks). Music keeps playing.");
Toggle hidePracticeButtons("hide-practice-buttons", "Hide Practice Buttons", Category::Visual, "Hides the checkpoint buttons in practice mode.");

Toggle autoCheckpoints("auto-checkpoints", "Auto Checkpoints", Category::Practice, "In practice mode, places a checkpoint for you every few seconds.");
FloatValue checkpointEvery("auto-checkpoints-every", "Every (s)", Category::Practice, "Seconds between checkpoints.", 2.f, 0.5f, 10.f, "%.1f s", "auto-checkpoints");

Toggle levelStats("label-level-stats", "Level Stats", Category::Labels, "Stars, difficulty, coins and object count of the level.");
Toggle gravityLabel("label-gravity", "Gravity Arrow", Category::Labels, "Shows which way gravity pulls player 1.");

char const* difficultyName(GJGameLevel* level) {
    if (level->m_demon.value() > 0) return "Demon";
    if (level->m_autoLevel) return "Auto";
    switch (level->m_stars.value()) {
        case 0: return "Unrated";
        case 1: return "Auto";
        case 2: return "Easy";
        case 3: return "Normal";
        case 4: case 5: return "Hard";
        case 6: case 7: return "Harder";
        case 8: case 9: return "Insane";
        default: return "Demon";
    }
}

void drawLabels(PlayLayer* pl) {
    if (levelStats && pl->m_level) {
        auto* level = pl->m_level;
        ImGui::Text("%s, %d stars, %d coins, %d objects", difficultyName(level),
            level->m_stars.value(), level->m_coins, level->m_objectCount.value());
    }
    if (gravityLabel && pl->m_player1) {
        bool up = pl->m_player1->m_isUpsideDown;
        ImGui::Text("Gravity: %s %s", up ? "^" : "v", up ? "up" : "down");
    }
}

$execute {
    labels::addExtra(drawLabels);
}

} // namespace

class $modify(VerdantWeek2BGL, GJBaseGameLayer) {
    void addToSection(GameObject* object) {
        GJBaseGameLayer::addToSection(object);
        if (noGlow && object && object->m_glowSprite && typeinfo_cast<PlayLayer*>(this)) {
            object->m_glowSprite->setVisible(false);
        }
    }
};

class $modify(VerdantWeek2PL, PlayLayer) {
    struct Fields {
        float sinceCheckpoint = 0.f;
        bool buttonsHidden = false;
    };

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->sinceCheckpoint = 0.f;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto* f = m_fields.self();

        if (m_uiLayer && m_uiLayer->m_checkpointMenu) {
            if (hidePracticeButtons) {
                m_uiLayer->m_checkpointMenu->setVisible(false);
                f->buttonsHidden = true;
            } else if (f->buttonsHidden) {
                m_uiLayer->m_checkpointMenu->setVisible(m_isPracticeMode);
                f->buttonsHidden = false;
            }
        }

        if (autoCheckpoints && m_isPracticeMode && !m_isPaused && m_uiLayer && m_player1 && !m_player1->m_isDead) {
            f->sinceCheckpoint += dt;
            if (f->sinceCheckpoint >= checkpointEvery.get()) {
                f->sinceCheckpoint = 0.f;
                m_uiLayer->onCheck(nullptr); // same as pressing the checkpoint button
            }
        }
    }
};

class $modify(VerdantWeek2Audio, FMODAudioEngine) {
    int playEffect(std::string path) {
        if (muteSfx) return 0;
        return FMODAudioEngine::playEffect(path);
    }

    int playEffect(std::string path, float speed, float unknown, float volume) {
        if (muteSfx) return 0;
        return FMODAudioEngine::playEffect(path, speed, unknown, volume);
    }

    int playEffectAdvanced(std::string path, float speed, float unknown, float volume, float pitch, bool fft, bool reverb,
        int startMillis, int endMillis, int fadeIn, int fadeOut, bool loop, int effectID, bool override, bool noPreload,
        int channelID, int uniqueID, float minInterval, int sfxGroup) {
        if (muteSfx) return 0;
        return FMODAudioEngine::playEffectAdvanced(path, speed, unknown, volume, pitch, fft, reverb, startMillis, endMillis,
            fadeIn, fadeOut, loop, effectID, override, noPreload, channelID, uniqueID, minInterval, sfxGroup);
    }
};
