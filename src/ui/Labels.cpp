// In-level text labels (FPS, CPS, percentage, noclip accuracy, ...), drawn
// as a click-through ImGui overlay in a corner of the screen.

#include "Menu.hpp"
#include "../core/Options.hpp"
#include "../core/State.hpp"

#include <Geode/Geode.hpp>
#include <imgui.h>

#include <cmath>
#include <ctime>
#include <optional>

using namespace geode::prelude;
using namespace verdant;

namespace {

constexpr auto L = Category::Labels;

Toggle fpsLabel("label-fps", "FPS", L, "Frames per second.");
Toggle cpsLabel("label-cps", "CPS", L, "Clicks per second, and total clicks this attempt.");
Toggle percentLabel("label-percent", "Percentage", L, "Accurate percentage, with decimals.");
Toggle attemptsLabel("label-attempts", "Attempts", L, "Attempt count for this level.");
Toggle jumpsLabel("label-jumps", "Jumps", L, "Jumps this attempt.");
Toggle noclipAccLabel("label-noclip-acc", "Noclip Accuracy", L, "Share of frames spent alive while noclip is on.");
Toggle noclipDeathLabel("label-noclip-deaths", "Noclip Deaths", L, "Times you would have died this attempt.");
Toggle bestRunLabel("label-best-run", "Best Run", L, "Longest run this session, from-to.");
Toggle levelNameLabel("label-level-name", "Level Name", L, "Level name and its ID.");
Toggle sessionTimeLabel("label-session", "Session Time", L, "Time since the game started.");
Toggle clockLabel("label-clock", "Clock", L, "Current time of day.");
Toggle labelRainbow("label-rainbow", "Label Rainbow", L, "Label text cycles through the rainbow.");
Toggle cheatIndicator("label-cheat", "Cheat Indicator", L, "A dot: green when this run is clean, red when safe mode is on.", false, true);

IntValue corner("label-corner", "Corner", L, "0 top-left, 1 top-right, 2 bottom-left, 3 bottom-right.", 0, 0, 3, "label-cheat");
FloatValue labelScale("label-scale", "Text Size", L, "Label text size.", 1.f, 0.5f, 3.f, "%.2f", "label-cheat");
FloatValue labelOpacity("label-opacity", "Opacity", L, "Label opacity.", 0.85f, 0.1f, 1.f, "%.2f", "label-cheat");

float currentFps() {
    // Smoothed over the last ~half second.
    static float fps = 60.f;
    float dt = ImGui::GetIO().DeltaTime;
    if (dt > 0.f) fps = fps * 0.95f + (1.f / dt) * 0.05f;
    return fps;
}

float percentOf(PlayLayer* pl) {
    if (!pl->m_player1 || pl->m_levelLength <= 0.f) return 0.f;
    return std::clamp(pl->m_player1->getPositionX() / pl->m_levelLength * 100.f, 0.f, 100.f);
}

std::string formatDuration(long seconds) {
    return fmt::format("{}:{:02}:{:02}", seconds / 3600, (seconds / 60) % 60, seconds % 60);
}

} // namespace

namespace verdant {
float currentPercent(PlayLayer* pl) { return percentOf(pl); }
}

static std::vector<std::function<void(PlayLayer*)>>& extraDrawers() {
    static std::vector<std::function<void(PlayLayer*)>> drawers;
    return drawers;
}

void verdant::labels::addExtra(std::function<void(PlayLayer*)> drawer) {
    extraDrawers().push_back(std::move(drawer));
}

void verdant::labels::draw() {
    float const fps = currentFps();
    auto* pl = PlayLayer::get();
    if (!pl) return;

    auto& s = State::get();
    auto& io = ImGui::GetIO();
    int const c = corner.get();
    ImVec2 const pivot(c % 2 ? 1.f : 0.f, c >= 2 ? 1.f : 0.f);
    ImVec2 const pos(c % 2 ? io.DisplaySize.x - 6.f : 6.f, c >= 2 ? io.DisplaySize.y - 6.f : 6.f);

    ImGui::SetNextWindowPos(pos, ImGuiCond_Always, pivot);
    ImGui::SetNextWindowBgAlpha(0.f);
    ImGui::Begin("##verdant-labels", nullptr,
        ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_AlwaysAutoResize |
        ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoSavedSettings |
        ImGuiWindowFlags_NoBringToFrontOnFocus);
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * labelScale.get());
    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, labelOpacity.get());
    if (labelRainbow) {
        float const hue = std::fmod(static_cast<float>(ImGui::GetTime()) * 0.15f, 1.f);
        ImGui::PushStyleColor(ImGuiCol_Text, static_cast<ImVec4>(ImColor::HSV(hue, 0.6f, 1.f)));
    }
    ImVec4 const textColor = ImGui::GetStyleColorVec4(ImGuiCol_Text);

    auto line = [&](std::string const& text, std::optional<ImVec4> color = std::nullopt) {
        ImGui::TextColored(color.value_or(textColor), "%s", text.c_str());
    };

    if (cheatIndicator) {
        bool cheating = s.cheatedThisAttempt || Registry::get().cheatsActive();
        line("\xE2\x97\x8F", cheating ? ImVec4(1.f, .3f, .3f, 1.f) : ImVec4(.3f, .95f, .45f, 1.f));
    }
    if (fpsLabel) line(fmt::format("{:.0f} FPS", fps));
    if (cpsLabel) line(fmt::format("{} CPS ({})", s.cps(), s.totalClicks));
    if (percentLabel) line(fmt::format("{:.2f}%", percentOf(pl)));
    if (attemptsLabel) line(fmt::format("Attempt {}", pl->m_attempts));
    if (jumpsLabel) line(fmt::format("{} Jumps", s.jumps));
    if (noclipAccLabel) {
        float acc = s.framesThisAttempt > 0 ? 100.f * (1.f - static_cast<float>(s.framesDead) / s.framesThisAttempt) : 100.f;
        line(fmt::format("{:.2f}% Accuracy", acc), acc < 100.f ? std::optional<ImVec4>(ImVec4(1.f, .55f, .55f, 1.f)) : std::nullopt);
    }
    if (noclipDeathLabel) line(fmt::format("{} Deaths", s.noclipDeaths));
    if (bestRunLabel) line(fmt::format("Best Run: {:.0f}-{:.0f}%", s.bestRunFrom, s.bestRunTo));
    if (levelNameLabel && pl->m_level) {
        line(fmt::format("{} ({})", std::string(pl->m_level->m_levelName), pl->m_level->m_levelID.value()));
    }
    if (sessionTimeLabel) {
        auto secs = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now() - s.sessionStart).count();
        line(formatDuration(static_cast<long>(secs)));
    }
    if (clockLabel) {
        std::time_t now = std::time(nullptr);
        char buf[16];
        std::strftime(buf, sizeof(buf), "%H:%M:%S", std::localtime(&now));
        line(buf);
    }
    for (auto& drawer : extraDrawers()) drawer(pl);

    if (labelRainbow) ImGui::PopStyleColor();
    ImGui::PopStyleVar();
    ImGui::PopFont();
    ImGui::End();
}
