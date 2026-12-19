// Global features: hide pause menu, no transition.

#include "../core/Options.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCTransitionFade.hpp>
#include <Geode/modify/PauseLayer.hpp>

using namespace geode::prelude;
using namespace verdant;

namespace {

constexpr auto G = Category::Global;

Toggle hidePauseMenu("hide-pause-menu", "Hide Pause Menu", G, "Pausing keeps the level in view. Press Esc again to resume.");
Toggle noTransition("no-transition", "No Transition", G, "Removes the fade between menus.");

} // namespace

class $modify(VerdantPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        if (hidePauseMenu) this->setVisible(false);
    }
};

class $modify(VerdantTransition, CCTransitionFade) {
    static CCTransitionFade* create(float duration, CCScene* scene) {
        return CCTransitionFade::create(noTransition ? 0.f : duration, scene);
    }
};
