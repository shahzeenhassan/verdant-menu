#include "Options.hpp"

#include <Geode/Geode.hpp>
#include <imgui.h>

#include <algorithm>

using namespace geode::prelude;

namespace verdant {

float g_speed = 1.f;
float g_rowReserve = 0.f;

char const* categoryName(Category cat) {
    switch (cat) {
        case Category::Global: return "Global";
        case Category::Practice: return "Practice";
        case Category::Visual: return "Visual";
        case Category::Labels: return "Labels";
        case Category::Player: return "Player";
        case Category::Bypass: return "Bypass";
        case Category::Utility: return "Utility";
        case Category::Optimize: return "Optimize";
        case Category::Display: return "Display";
        case Category::Speedhack: return "Speedhack";
        default: return "?";
    }
}

static void tooltip(std::string const& desc) {
    if (!desc.empty() && ImGui::IsItemHovered(ImGuiHoveredFlags_DelayShort)) {
        ImGui::SetTooltip("%s", desc.c_str());
    }
}

Option::Option(char const* id, char const* name, Category cat, char const* desc, char const* parent)
  : m_id(id), m_name(name), m_desc(desc), m_parent(parent ? parent : ""), m_cat(cat) {
    Registry::get().add(this);
}

// ---- Toggle ----

Toggle::Toggle(char const* id, char const* name, Category cat, char const* desc, bool cheat, bool def, char const* parent)
  : Option(id, name, cat, desc, parent), m_value(def), m_default(def), m_cheat(cheat) {}

void Toggle::set(bool value) {
    if (value == m_value) return;
    m_value = value;
    this->save();
    if (m_onChange) m_onChange(value);
}

bool Toggle::draw() {
    // Rendered like the reference menu: a selectable row whose text turns
    // green when the feature is on.
    bool const on = m_value;
    if (on) ImGui::PushStyleColor(ImGuiCol_Text, ImGui::GetStyleColorVec4(ImGuiCol_CheckMark));
    bool clicked = ImGui::Selectable((m_name + "##" + m_id).c_str(), false, ImGuiSelectableFlags_NoAutoClosePopups,
        ImVec2(ImGui::GetContentRegionAvail().x - g_rowReserve, 0));
    if (on) ImGui::PopStyleColor();
    tooltip(m_desc + (m_cheat ? "\n(Cheat: enables safe mode while on)" : ""));
    if (clicked) this->set(!m_value);
    return clicked;
}

void Toggle::load() {
    m_value = Mod::get()->getSavedValue<bool>(m_id, m_default);
    if (m_onChange) m_onChange(m_value);
}

void Toggle::save() const {
    Mod::get()->setSavedValue<bool>(m_id, m_value);
}

// ---- FloatValue ----

FloatValue::FloatValue(char const* id, char const* name, Category cat, char const* desc, float def, float min, float max, char const* fmt, char const* parent)
  : Option(id, name, cat, desc, parent), m_value(def), m_default(def), m_min(min), m_max(max), m_fmt(fmt) {}

void FloatValue::set(float value) {
    value = std::clamp(value, m_min, m_max);
    if (value == m_value) return;
    m_value = value;
    this->save();
    if (m_onChange) m_onChange(value);
}

bool FloatValue::draw() {
    ImGui::TextUnformatted(m_name.c_str());
    tooltip(m_desc);
    ImGui::SameLine(ImGui::GetContentRegionMax().x * 0.55f);
    ImGui::SetNextItemWidth(-FLT_MIN);
    float v = m_value;
    bool changed = ImGui::DragFloat(("##" + m_id).c_str(), &v, (m_max - m_min) / 500.f, m_min, m_max, m_fmt.c_str(), ImGuiSliderFlags_AlwaysClamp);
    if (changed) this->set(v);
    return changed;
}

void FloatValue::load() {
    m_value = std::clamp(static_cast<float>(Mod::get()->getSavedValue<double>(m_id, m_default)), m_min, m_max);
    if (m_onChange) m_onChange(m_value);
}

void FloatValue::save() const {
    Mod::get()->setSavedValue<double>(m_id, m_value);
}

// ---- IntValue ----

IntValue::IntValue(char const* id, char const* name, Category cat, char const* desc, int def, int min, int max, char const* parent)
  : Option(id, name, cat, desc, parent), m_value(def), m_default(def), m_min(min), m_max(max) {}

void IntValue::set(int value) {
    value = std::clamp(value, m_min, m_max);
    if (value == m_value) return;
    m_value = value;
    this->save();
    if (m_onChange) m_onChange(value);
}

bool IntValue::draw() {
    ImGui::TextUnformatted(m_name.c_str());
    tooltip(m_desc);
    ImGui::SameLine(ImGui::GetContentRegionMax().x * 0.55f);
    ImGui::SetNextItemWidth(-FLT_MIN);
    int v = m_value;
    bool changed = ImGui::InputInt(("##" + m_id).c_str(), &v, 0, 0);
    if (changed) this->set(v);
    return changed;
}

void IntValue::load() {
    m_value = std::clamp(static_cast<int>(Mod::get()->getSavedValue<int64_t>(m_id, m_default)), m_min, m_max);
    if (m_onChange) m_onChange(m_value);
}

void IntValue::save() const {
    Mod::get()->setSavedValue<int64_t>(m_id, m_value);
}

// ---- Action ----

Action::Action(char const* id, char const* name, Category cat, char const* desc, std::function<void()> fn, char const* parent)
  : Option(id, name, cat, desc, parent), m_fn(std::move(fn)) {}

bool Action::draw() {
    bool clicked = ImGui::Button((m_name + "##" + m_id).c_str(), ImVec2(-FLT_MIN, 0));
    tooltip(m_desc);
    if (clicked && m_fn) {
        // Run outside ImGui's frame, on the next cocos tick, so actions that
        // change scenes are safe.
        auto fn = m_fn;
        Loader::get()->queueInMainThread([fn] { fn(); });
    }
    return clicked;
}

// ---- Registry ----

Registry& Registry::get() {
    static Registry instance;
    return instance;
}

std::vector<Option*> Registry::children(std::string const& parentId) const {
    std::vector<Option*> out;
    for (auto* opt : m_options) {
        if (opt->parent() == parentId) out.push_back(opt);
    }
    return out;
}

bool Registry::hasChildren(std::string const& parentId) const {
    return std::any_of(m_options.begin(), m_options.end(), [&](Option* o) { return o->parent() == parentId; });
}

void Registry::loadAll() {
    for (auto* opt : m_options) opt->load();
}

void Registry::saveAll() const {
    for (auto* opt : m_options) opt->save();
}

bool Registry::cheatsActive() const {
    if (g_speed != 1.f) return true;
    for (auto* opt : m_options) {
        if (auto* t = dynamic_cast<Toggle*>(opt); t && t->isCheat() && t->on()) return true;
    }
    return false;
}

} // namespace verdant
