// Verdant Menu entry point: sets up ImGui, loads saved options, and handles
// the open-menu key.

#include "core/Options.hpp"
#include "ui/Menu.hpp"

#include <Geode/Geode.hpp>
#include <imgui-cocos.hpp>
#include <imgui.h>

using namespace geode::prelude;
using namespace verdant;

$on_mod(Loaded) {
    Registry::get().loadAll();

    ImGuiCocos::get()
        .setup([] {
            menu::applyTheme();
            auto& io = ImGui::GetIO();
            auto font = (Mod::get()->getResourcesDir() / "DroidSans.ttf").string();
            if (std::filesystem::exists(font)) {
                io.Fonts->AddFontFromFileTTF(font.c_str(), 17.f);
            }
            ImGui::GetStyle().FontScaleMain = static_cast<float>(Mod::get()->getSavedValue<double>("ui-scale", 1.0));
        })
        .draw([] {
            labels::draw();
            menu::draw();
        });

    // ImGui stays on so labels can draw; the menu windows open and close on
    // their own. Clicks pass through to the game unless they land on a window.
    ImGuiCocos::get().setVisible(true);
}

$execute {
    KeyboardInputEvent().listen([](KeyboardInputData& evt) {
        if (evt.action != KeyboardInputData::Action::Press) return false;

        if (menu::isWaitingForKey()) {
            if (evt.key != KEY_Escape) menu::setMenuKey(static_cast<int>(evt.key));
            else menu::setMenuKey(menu::menuKey());
            return true;
        }
        if (static_cast<int>(evt.key) == menu::menuKey()) {
            // Don't steal the key while typing in a text box.
            if (ImGuiCocos::get().isInitialized() && ImGui::GetIO().WantTextInput) return false;
            menu::toggle();
            return true;
        }
        return false;
    }).leak();
}
