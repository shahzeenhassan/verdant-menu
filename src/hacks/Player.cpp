// Player features: noclip, jump hack, auto clicker, hide player, and
// click/jump tracking for labels.

#include "../core/Options.hpp"
#include "../core/State.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

using namespace geode::prelude;
using namespace verdant;

namespace {

constexpr auto P = Category::Player;

Toggle noclip("noclip", "Noclip", P, "You can't die. Noclip deaths and accuracy can be shown as labels.", true);
Toggle noclipP1("noclip-p1", "Player 1", P, "Noclip applies to player 1.", false, true, "noclip");
Toggle noclipP2("noclip-p2", "Player 2", P, "Noclip applies to player 2.", false, true, "noclip");

Toggle jumpHack("jump-hack", "Jump Hack", P, "Jump in mid-air, as many times as you like.", true);

Toggle autoClicker("auto-clicker", "Auto Clicker", P, "Clicks for you, at a set rhythm.", true);
IntValue clickHold("auto-clicker-hold", "Hold (frames)", P, "Frames to hold each click.", 2, 1, 240, "auto-clicker");
IntValue clickRelease("auto-clicker-release", "Release (frames)", P, "Frames between clicks.", 2, 1, 240, "auto-clicker");
Toggle clickP2("auto-clicker-p2", "Also Player 2", P, "Click for player 2 as well in dual mode.", false, false, "auto-clicker");

Toggle hidePlayer("hide-player", "Hide Player", P, "Makes the icons invisible.");

} // namespace

class $modify(VerdantPlayerPL, PlayLayer) {
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (noclip && object != m_anticheatSpike && !State::get().forceKill) {
            bool const isP1 = player == m_player1;
            if ((isP1 && noclipP1) || (!isP1 && noclipP2)) {
                State::get().diedThisFrame = true;
                return;
            }
        }
        PlayLayer::destroyPlayer(player, object);
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        bool const visible = !hidePlayer;
        if (m_player1) m_player1->setVisible(visible);
        if (m_player2) m_player2->setVisible(visible);
    }
};

class $modify(VerdantPlayerBGL, GJBaseGameLayer) {
    struct Fields {
        int m_clickFrame = 0;
        bool m_holding = false;
    };

    void handleButton(bool down, int button, bool isPlayer1) {
        if (down) State::get().recordClick();
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
    }

    void update(float dt) {
        bool const inLevel = typeinfo_cast<PlayLayer*>(this) != nullptr;

        if (inLevel && jumpHack) {
            if (m_player1) m_player1->m_isOnGround = true;
            if (m_player2) m_player2->m_isOnGround = true;
        }

        if (inLevel && autoClicker) {
            auto* f = m_fields.self();
            ++f->m_clickFrame;
            int const limit = f->m_holding ? clickHold.get() : clickRelease.get();
            if (f->m_clickFrame >= limit) {
                f->m_clickFrame = 0;
                f->m_holding = !f->m_holding;
                this->handleButton(f->m_holding, 1, true);
                if (clickP2 && m_gameState.m_isDualMode) this->handleButton(f->m_holding, 1, false);
            }
        } else if (m_fields->m_holding) {
            // Let go if the auto clicker was switched off mid-click.
            m_fields->m_holding = false;
            m_fields->m_clickFrame = 0;
            this->handleButton(false, 1, true);
            this->handleButton(false, 1, false);
        }

        GJBaseGameLayer::update(dt);
    }
};

class $modify(VerdantPlayerObj, PlayerObject) {
    void incrementJumps() {
        PlayerObject::incrementJumps();
        if (!m_isSecondPlayer) ++State::get().jumps;
    }
};
