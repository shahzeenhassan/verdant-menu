// Display and speed: FPS unlock, speedhack, audio pitch, no particles.

#include "../core/Options.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <imgui.h>

#include <cmath>

using namespace geode::prelude;
using namespace verdant;

namespace {

void applyFps();
void applyPitch();

Toggle unlockFps("unlock-fps", "Unlock FPS", Category::Display, "Runs the game at the frame rate below.");
IntValue fpsValue("unlock-fps-value", "FPS", Category::Display, "Target frame rate.", 240, 30, 1000);

Toggle speedhack("speedhack", "Speedhack", Category::Speedhack, "Speeds the game up or slows it down.", false);
FloatValue speedValue("speedhack-value", "Speed", Category::Speedhack, "Game speed. Anything but 1x turns safe mode on.", 1.f, 0.1f, 4.f, "%.2fx");
Toggle speedKeys("speedhack-keys", "Speedhack Hotkeys", Category::Speedhack, "Press - and = to lower or raise the game speed by 0.1x. Turns the speedhack on.");
Toggle audioPitch("speedhack-audio", "Audio Pitch", Category::Speedhack, "Music speeds up and slows down with the game.", false, true);

Toggle noParticles("no-particles", "No Particles", Category::Optimize, "Hides all particle effects, for more FPS.");

void applyFps() {
    if (!CCDirector::get()) return;
    if (unlockFps) {
        CCDirector::get()->setAnimationInterval(1.0 / fpsValue.get());
    } else if (auto* gm = GameManager::get()) {
        // Hand control back to GD's own FPS setting.
        gm->updateCustomFPS();
    }
}

void refreshSpeed() {
    g_speed = speedhack ? speedValue.get() : 1.f;
    queueInMainThread([] { applyPitch(); });
}

void applyPitch() {
    auto* engine = FMODAudioEngine::get();
    if (!engine || !engine->m_globalChannel) return;
    engine->m_globalChannel->setPitch(audioPitch ? g_speed : 1.f);
}

$execute {
    KeyboardInputEvent().listen([](KeyboardInputData& evt) {
        if (!speedKeys || evt.action == KeyboardInputData::Action::Release) return false;
        if (evt.key != KEY_OEMMinus && evt.key != KEY_OEMPlus) return false;
        if (ImGui::GetCurrentContext() && ImGui::GetIO().WantTextInput) return false;
        float const step = evt.key == KEY_OEMPlus ? 0.1f : -0.1f;
        speedValue.set(std::round((speedValue.get() + step) * 10.f) / 10.f);
        speedhack.set(true);
        Notification::create(fmt::format("Speed {:.1f}x", speedValue.get()), NotificationIcon::Info, 0.6f)->show();
        return true;
    }).leak();

    // Options load while the game is still starting, so apply changes on the
    // next main-thread tick, once the director and audio engine exist.
    unlockFps.onChange([](bool) { queueInMainThread([] { applyFps(); }); });
    fpsValue.onChange([](int) { queueInMainThread([] { applyFps(); }); });
    speedhack.onChange([](bool) { refreshSpeed(); });
    speedValue.onChange([](float) { refreshSpeed(); });
    audioPitch.onChange([](bool) { queueInMainThread([] { applyPitch(); }); });
}

} // namespace

class $modify(VerdantScheduler, CCScheduler) {
    void update(float dt) {
        CCScheduler::update(dt * g_speed);
    }
};

class $modify(VerdantDisplayPL, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        // GD can reset these when a level loads.
        if (unlockFps) applyFps();
        applyPitch();
        return true;
    }
};

class $modify(VerdantParticles, CCParticleSystemQuad) {
    void draw() {
        if (noParticles) return;
        CCParticleSystemQuad::draw();
    }
};
