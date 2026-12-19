// Practice features: auto practice, respawn time, practice music.

#include "../core/Options.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/GameStatsManager.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using namespace verdant;

namespace {

constexpr auto Pr = Category::Practice;

Toggle autoPractice("auto-practice", "Auto Practice", Pr, "Starts every level in practice mode.");
Toggle respawnTime("respawn-time", "Respawn Time", Pr, "Changes how long you wait before respawning.");
FloatValue respawnDelay("respawn-time-value", "Delay (s)", Pr, "Seconds before respawning. 0 is instant.", 0.f, 0.f, 3.f, "%.2f s", "respawn-time");
Toggle practiceMusic("practice-music", "Practice Music", Pr, "Plays the level's song in practice mode, without buying the item.");

// GD's respawn is a sequence action with this tag.
constexpr int kRespawnActionTag = 0x10;

} // namespace

class $modify(VerdantPracticePL, PlayLayer) {
    void startGame() {
        PlayLayer::startGame();
        if (autoPractice && !m_isPracticeMode) this->togglePracticeMode(true);
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);

        if (!respawnTime || !player || !player->m_isDead) return;
        if (!this->getActionByTag(kRespawnActionTag)) return;

        this->stopActionByTag(kRespawnActionTag);
        auto* seq = CCSequence::create(
            CCDelayTime::create(respawnDelay.get()),
            CCCallFunc::create(this, callfunc_selector(PlayLayer::delayedResetLevel)),
            nullptr
        );
        seq->setTag(kRespawnActionTag);
        this->runAction(seq);
    }
};

class $modify(VerdantPracticeGSM, GameStatsManager) {
    bool isItemUnlocked(UnlockType type, int id) {
        // Item 17 is the practice music sync shop item.
        if (practiceMusic && type == UnlockType::GJItem && id == 17) return true;
        return GameStatsManager::isItemUnlocked(type, id);
    }
};
