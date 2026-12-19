// Utility actions.

#include "../core/Options.hpp"

#include <Geode/Geode.hpp>

using namespace geode::prelude;
using namespace verdant;

namespace {

constexpr auto U = Category::Utility;

Action restartLevel("restart-level", "Restart Level", U, "Restarts the level you are playing.", [] {
    if (auto* pl = PlayLayer::get()) pl->resetLevelFromStart();
});

Action openSaveFolder("open-save-folder", "Open Save Folder", U, "Opens GD's save folder.", [] {
    utils::file::openFolder(dirs::getSaveDir());
});

Action openModFolder("open-mod-folder", "Open Menu Folder", U, "Opens Verdant Menu's own save folder.", [] {
    utils::file::openFolder(Mod::get()->getSaveDir());
});

Action resetMenu("reset-menu", "Reset All Options", U, "Turns every feature off and resets values.", [] {
    createQuickPopup("Reset All Options", "Turn every Verdant Menu feature off and reset all values?", "Cancel", "Reset",
        [](auto, bool confirmed) {
            if (!confirmed) return;
            Mod::get()->getSaveContainer() = matjson::Value::object();
            Registry::get().loadAll();
        });
});

Action restartGame("restart-game", "Restart Game", U, "Saves and restarts Geometry Dash.", [] {
    utils::game::restart(true);
});

} // namespace
