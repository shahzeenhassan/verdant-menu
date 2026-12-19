// The Verdant Menu interface: one ImGui window per category, laid out in
// columns, with a green theme, search, and settings popups for features that
// have extra options.

#include "Menu.hpp"
#include "../core/Options.hpp"

#include <Geode/Geode.hpp>
#include <imgui-cocos.hpp>
#include <imgui.h>
#include <misc/cpp/imgui_stdlib.h>

#include <algorithm>
#include <cctype>

using namespace geode::prelude;
using namespace verdant;

namespace verdant::menu {

static bool s_open = false;
static std::string s_search;
static bool s_waitingForKey = false;

bool isOpen() { return s_open; }
void setOpen(bool open) { s_open = open; }
void toggle() { s_open = !s_open; }

int menuKey() {
    return static_cast<int>(Mod::get()->getSavedValue<int64_t>("menu-key", static_cast<int64_t>(KEY_Tab)));
}

bool isWaitingForKey() { return s_waitingForKey; }

void setMenuKey(int key) {
    Mod::get()->setSavedValue<int64_t>("menu-key", key);
    s_waitingForKey = false;
}

// ---- theme ----

static ImVec4 rgb(int r, int g, int b, float a = 1.f) {
    return ImVec4(r / 255.f, g / 255.f, b / 255.f, a);
}

void applyTheme() {
    auto& style = ImGui::GetStyle();
    style = ImGuiStyle();
    style.WindowRounding = 4.f;
    style.FrameRounding = 3.f;
    style.PopupRounding = 4.f;
    style.GrabRounding = 3.f;
    style.WindowBorderSize = 0.f;
    style.WindowPadding = ImVec2(8, 6);
    style.ItemSpacing = ImVec2(6, 5);
    style.WindowTitleAlign = ImVec2(0.f, 0.5f);
    style.FramePadding = ImVec2(6, 4);
    style.ScrollbarSize = 8.f;

    auto* c = style.Colors;
    auto const bg = rgb(24, 26, 29, 0.97f);
    auto const accent = rgb(36, 138, 84);
    auto const accentHi = rgb(48, 168, 104);
    auto const text = rgb(222, 226, 224);

    c[ImGuiCol_Text] = text;
    c[ImGuiCol_TextDisabled] = rgb(130, 136, 134);
    c[ImGuiCol_WindowBg] = bg;
    c[ImGuiCol_PopupBg] = rgb(30, 33, 36, 0.98f);
    c[ImGuiCol_Border] = rgb(60, 64, 68);
    c[ImGuiCol_TitleBg] = accent;
    c[ImGuiCol_TitleBgActive] = accent;
    c[ImGuiCol_TitleBgCollapsed] = accent;
    c[ImGuiCol_FrameBg] = rgb(16, 17, 19);
    c[ImGuiCol_FrameBgHovered] = rgb(36, 40, 44);
    c[ImGuiCol_FrameBgActive] = rgb(40, 46, 50);
    c[ImGuiCol_Button] = rgb(40, 44, 48);
    c[ImGuiCol_ButtonHovered] = rgb(52, 58, 62);
    c[ImGuiCol_ButtonActive] = accent;
    c[ImGuiCol_Header] = rgb(40, 44, 48);
    c[ImGuiCol_HeaderHovered] = rgb(44, 50, 54);
    c[ImGuiCol_HeaderActive] = accent;
    c[ImGuiCol_CheckMark] = rgb(92, 214, 140); // also used as the "feature on" text color
    c[ImGuiCol_SliderGrab] = accent;
    c[ImGuiCol_SliderGrabActive] = accentHi;
    c[ImGuiCol_ScrollbarBg] = rgb(0, 0, 0, 0);
    c[ImGuiCol_ScrollbarGrab] = rgb(60, 64, 68);
    c[ImGuiCol_Separator] = rgb(60, 64, 68);
    c[ImGuiCol_NavHighlight] = accentHi;
}

// ---- helpers ----

static std::string lower(std::string s) {
    std::transform(s.begin(), s.end(), s.begin(), [](unsigned char ch) { return std::tolower(ch); });
    return s;
}

static bool matchesSearch(Option* opt) {
    if (s_search.empty()) return true;
    auto q = lower(s_search);
    if (lower(opt->name()).find(q) != std::string::npos) return true;
    // A toggle also matches when one of its settings does.
    for (auto* child : Registry::get().children(opt->id())) {
        if (lower(child->name()).find(q) != std::string::npos) return true;
    }
    return false;
}

// Draws an option and, if it has settings, a small arrow that opens them.
static void drawOption(Option* opt) {
    auto& reg = Registry::get();
    bool const hasChildren = reg.hasChildren(opt->id());
    float const arrowW = ImGui::GetFrameHeight();

    g_rowReserve = hasChildren ? arrowW + ImGui::GetStyle().ItemSpacing.x : 0.f;
    opt->draw();
    g_rowReserve = 0.f;
    if (!hasChildren) return;

    ImGui::SameLine(ImGui::GetContentRegionMax().x - arrowW);
    auto popupId = "settings##" + opt->id();
    ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
    if (ImGui::ArrowButton(("arrow##" + opt->id()).c_str(), ImGuiDir_Right)) {
        ImGui::OpenPopup(popupId.c_str());
    }
    ImGui::PopStyleColor();

    ImGui::SetNextWindowSizeConstraints(ImVec2(240, 0), ImVec2(400, FLT_MAX));
    if (ImGui::BeginPopup(popupId.c_str())) {
        ImGui::TextDisabled("%s", opt->name().c_str());
        ImGui::Separator();
        for (auto* child : reg.children(opt->id())) {
            drawOption(child);
        }
        ImGui::EndPopup();
    }
}

static float windowWidth() {
    return 230.f;
}

static void beginCategoryWindow(char const* title, int column, float y = 10.f) {
    float const w = windowWidth();
    ImGui::SetNextWindowPos(ImVec2(10.f + column * (w + 8.f), y), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSizeConstraints(ImVec2(w, 0), ImVec2(w, ImGui::GetIO().DisplaySize.y - 20.f));
    ImGui::Begin(title, nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoScrollbar);
}

static void drawCategory(Category cat) {
    for (auto* opt : Registry::get().all()) {
        if (opt->category() != cat || !opt->parent().empty()) continue;
        if (!matchesSearch(opt)) continue;
        drawOption(opt);
    }
}

// ---- main window ----

static void drawMainWindow() {
    beginCategoryWindow("Verdant Menu", 0);

    ImGui::SetNextItemWidth(-FLT_MIN);
    ImGui::InputTextWithHint("##search", "Search", &s_search);

    auto& style = ImGui::GetStyle();
    float scale = static_cast<float>(Mod::get()->getSavedValue<double>("ui-scale", 1.0));
    ImGui::TextUnformatted("Interface Scale");
    ImGui::SameLine(ImGui::GetContentRegionMax().x * 0.55f);
    ImGui::SetNextItemWidth(-FLT_MIN);
    if (ImGui::DragFloat("##ui-scale", &scale, 0.01f, 0.5f, 2.5f, "%.2f", ImGuiSliderFlags_AlwaysClamp)) {
        Mod::get()->setSavedValue<double>("ui-scale", scale);
    }
    style.FontScaleMain = scale;

    // Menu key (desktop only; on phones the floating button opens the menu).
#ifndef GEODE_IS_MOBILE
    ImGui::TextUnformatted("Open Menu");
    ImGui::SameLine(ImGui::GetContentRegionMax().x * 0.55f);
    std::string label = s_waitingForKey ? "Press a key..." : std::string(CCKeyboardDispatcher::get()->keyToString(static_cast<enumKeyCodes>(menuKey())));
    if (ImGui::Button((label + "##menukey").c_str(), ImVec2(-FLT_MIN, 0))) {
        s_waitingForKey = true;
    }
#endif

    drawCategory(Category::Global);

    if (ImGui::CollapsingHeader("Display", ImGuiTreeNodeFlags_DefaultOpen)) {
        drawCategory(Category::Display);
    }
    if (ImGui::CollapsingHeader("Speedhack", ImGuiTreeNodeFlags_DefaultOpen)) {
        drawCategory(Category::Speedhack);
    }
    if (ImGui::CollapsingHeader("Info")) {
        ImGui::TextWrapped("Verdant Menu %s", Mod::get()->getVersion().toVString().c_str());
        ImGui::TextWrapped("Two new features every week. See the changelog on the mod page.");
        bool const cheats = Registry::get().cheatsActive();
        ImGui::TextColored(cheats ? ImVec4(1.f, .35f, .35f, 1.f) : ImVec4(.4f, .9f, .55f, 1.f),
            cheats ? "Cheats on: progress will not save" : "No cheats on");
    }

    ImGui::End();
}

static void drawMobileButton() {
#ifdef GEODE_IS_MOBILE
    ImGui::SetNextWindowPos(ImVec2(10, 120), ImGuiCond_FirstUseEver);
    ImGui::Begin("##verdant-button", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoBackground | ImGuiWindowFlags_NoFocusOnAppearing);
    ImGui::PushStyleColor(ImGuiCol_Button, rgb(36, 138, 84, 0.85f));
    if (ImGui::Button("V", ImVec2(44, 44))) toggle();
    ImGui::PopStyleColor();
    ImGui::End();
#endif
}

void draw() {
    drawMobileButton();
    if (!s_open) return;

    drawMainWindow();

    // Columns follow the reference layout; Bypass sits under the main window.
    static constexpr struct { Category cat; int column; } layout[] = {
        { Category::Practice, 1 },
        { Category::Visual, 2 },
        { Category::Labels, 3 },
        { Category::Player, 4 },
        { Category::Utility, 5 },
        { Category::Optimize, 6 },
    };
    for (auto const& entry : layout) {
        beginCategoryWindow(categoryName(entry.cat), entry.column);
        drawCategory(entry.cat);
        ImGui::End();
    }
    beginCategoryWindow(categoryName(Category::Bypass), 0, 560.f);
    drawCategory(Category::Bypass);
    ImGui::End();
}

} // namespace verdant::menu
