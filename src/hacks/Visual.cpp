// Visual features: hitboxes, no shake, no mirror, death/spawn effects.

#include "../core/Options.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;
using namespace verdant;

namespace {

constexpr auto V = Category::Visual;

Toggle showHitboxes("show-hitboxes", "Show Hitboxes", V, "Draws hitboxes for the player and objects.");
Toggle hitboxesOnDeath("hitboxes-on-death", "Hitboxes on Death", V, "Draws hitboxes only once you die.");
Toggle noShake("no-shake", "No Shake", V, "Turns off camera shake.");
Toggle noMirror("no-mirror", "No Mirror", V, "Ignores mirror portals.", true);
Toggle noDeathEffect("no-death-effect", "No Death Effect", V, "Hides the explosion when you die.");
Toggle noSpawnEffect("no-respawn-blink", "No Respawn Blink", V, "Skips the flash when you respawn.");

} // namespace

class $modify(VerdantVisualPL, PlayLayer) {
    struct Fields {
        bool m_drawing = false;
    };

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        bool const dead = m_player1 && m_player1->m_isDead;
        bool const want = showHitboxes || (hitboxesOnDeath && dead);

        if (want) {
            m_fields->m_drawing = true;
            m_isDebugDrawEnabled = true;
            if (m_debugDrawNode) m_debugDrawNode->setVisible(true);
            this->updateDebugDraw();
        } else if (m_fields->m_drawing) {
            // Hand control back to GD's own "show hitboxes in practice" option.
            m_fields->m_drawing = false;
            m_isDebugDrawEnabled = false;
            if (m_debugDrawNode) m_debugDrawNode->clear();
            this->updateDebugDrawSettings();
        }
    }
};

class $modify(VerdantVisualBGL, GJBaseGameLayer) {
    void shakeCamera(float duration, float strength, float interval) {
        if (noShake) return;
        GJBaseGameLayer::shakeCamera(duration, strength, interval);
    }

    void toggleFlipped(bool flip, bool noEffects) {
        if (noMirror) flip = false;
        GJBaseGameLayer::toggleFlipped(flip, noEffects);
    }
};

class $modify(VerdantVisualPO, PlayerObject) {
    void playDeathEffect() {
        if (noDeathEffect) return;
        PlayerObject::playDeathEffect();
    }

    void playSpawnEffect() {
        if (noSpawnEffect) return;
        PlayerObject::playSpawnEffect();
    }
};
