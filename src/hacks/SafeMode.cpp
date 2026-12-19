// Safe mode and per-attempt stats.
//
// Any attempt in which a cheat was on is played as a test-mode run: GD then
// saves no progress, no new best, no completion and no rewards for it. This
// keeps cheated runs out of your stats and out of anything online.

#include "../core/Options.hpp"
#include "../core/State.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using namespace verdant;

namespace verdant {
float currentPercent(PlayLayer* pl);
}

namespace {

Toggle safeMode("safe-mode", "Safe Mode", Category::Global,
    "Never save progress, even without cheats on. (Cheats always turn safe mode on for that attempt.)");

} // namespace

class $modify(VerdantSafePL, PlayLayer) {
    struct Fields {
        bool m_originalTestMode = false;
        bool m_wasDead = false;
    };

    void enforce() {
        auto& s = State::get();
        if (safeMode || Registry::get().cheatsActive()) s.cheatedThisAttempt = true;
        if (s.cheatedThisAttempt) m_isTestMode = true;
    }

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        m_fields->m_originalTestMode = m_isTestMode;
        State::get().resetAttempt(currentPercent(this));
        this->enforce();
        return true;
    }

    void resetLevel() {
        // A fresh attempt: clean unless a cheat is still on.
        m_isTestMode = m_fields->m_originalTestMode;
        PlayLayer::resetLevel();
        auto& s = State::get();
        s.resetAttempt(currentPercent(this));
        m_fields->m_wasDead = false;
        this->enforce();
    }

    void postUpdate(float dt) {
        this->enforce();
        PlayLayer::postUpdate(dt);

        auto& s = State::get();
        ++s.framesThisAttempt;
        if (s.diedThisFrame) {
            ++s.framesDead;
            if (!m_fields->m_wasDead) ++s.noclipDeaths;
        }
        m_fields->m_wasDead = s.diedThisFrame;
        s.diedThisFrame = false;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        this->enforce();
        PlayLayer::destroyPlayer(player, object);

        if (player && player->m_isDead) {
            auto& s = State::get();
            float to = currentPercent(this);
            if (to - s.runStart > s.bestRunTo - s.bestRunFrom) {
                s.bestRunFrom = s.runStart;
                s.bestRunTo = to;
            }
        }
    }

    void levelComplete() {
        this->enforce();
        PlayLayer::levelComplete();
    }
};
