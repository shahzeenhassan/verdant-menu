#pragma once

// Verdant Menu option registry.
//
// Every feature is a static object declared in a file under src/hacks/.
// Declaring it registers it with the menu automatically, and its value is
// saved and loaded through Geode's saved values. To add a feature you only
// create the option and the hook that reads it: no menu code to touch.

#include <functional>
#include <string>
#include <vector>

namespace verdant {

enum class Category {
    Global,
    Practice,
    Visual,
    Labels,
    Player,
    Bypass,
    Utility,
    Optimize,
    Display,   // shown inside the main window
    Speedhack, // shown inside the main window
    COUNT
};

char const* categoryName(Category cat);

class Option {
public:
    // `parent` is the id of a toggle this option belongs to. Child options are
    // shown in that toggle's settings popup (the arrow beside it) instead of
    // in the category window.
    Option(char const* id, char const* name, Category cat, char const* desc, char const* parent);
    virtual ~Option() = default;

    std::string const& id() const { return m_id; }
    std::string const& name() const { return m_name; }
    std::string const& description() const { return m_desc; }
    std::string const& parent() const { return m_parent; }
    Category category() const { return m_cat; }

    // Draws the widget. Returns true if the value changed.
    virtual bool draw() = 0;
    virtual void load() {}
    virtual void save() const {}

protected:
    std::string m_id;
    std::string m_name;
    std::string m_desc;
    std::string m_parent;
    Category m_cat;
};

// An on/off feature. `cheat` toggles force safe mode while they are on, so a
// run that used them never saves progress or counts toward anything online.
class Toggle : public Option {
public:
    Toggle(char const* id, char const* name, Category cat, char const* desc, bool cheat = false, bool def = false, char const* parent = "");

    bool on() const { return m_value; }
    operator bool() const { return m_value; }
    bool isCheat() const { return m_cheat; }
    void set(bool value);
    Toggle& onChange(std::function<void(bool)> cb) { m_onChange = std::move(cb); return *this; }

    bool draw() override;
    void load() override;
    void save() const override;

private:
    bool m_value;
    bool m_default;
    bool m_cheat;
    std::function<void(bool)> m_onChange;
};

class FloatValue : public Option {
public:
    FloatValue(char const* id, char const* name, Category cat, char const* desc, float def, float min, float max, char const* fmt = "%.2f", char const* parent = "");

    float get() const { return m_value; }
    operator float() const { return m_value; }
    void set(float value);
    FloatValue& onChange(std::function<void(float)> cb) { m_onChange = std::move(cb); return *this; }

    bool draw() override;
    void load() override;
    void save() const override;

private:
    float m_value, m_default, m_min, m_max;
    std::string m_fmt;
    std::function<void(float)> m_onChange;
};

class IntValue : public Option {
public:
    IntValue(char const* id, char const* name, Category cat, char const* desc, int def, int min, int max, char const* parent = "");

    int get() const { return m_value; }
    operator int() const { return m_value; }
    void set(int value);
    IntValue& onChange(std::function<void(int)> cb) { m_onChange = std::move(cb); return *this; }

    bool draw() override;
    void load() override;
    void save() const override;

private:
    int m_value, m_default, m_min, m_max;
    std::function<void(int)> m_onChange;
};

// A one-shot action, drawn as a full-width button.
class Action : public Option {
public:
    Action(char const* id, char const* name, Category cat, char const* desc, std::function<void()> fn, char const* parent = "");
    bool draw() override;

private:
    std::function<void()> m_fn;
};

class Registry {
public:
    static Registry& get();

    void add(Option* opt) { m_options.push_back(opt); }
    std::vector<Option*> const& all() const { return m_options; }
    std::vector<Option*> children(std::string const& parentId) const;
    bool hasChildren(std::string const& parentId) const;

    void loadAll();
    void saveAll() const;

    // True when any cheat toggle is on, or the speedhack is not 1x.
    bool cheatsActive() const;

private:
    std::vector<Option*> m_options;
};

// Set by speedhack: the extra cheat condition that is not a plain toggle.
extern float g_speed;

// Width the menu keeps free at the end of a row (for the settings arrow).
extern float g_rowReserve;

} // namespace verdant
