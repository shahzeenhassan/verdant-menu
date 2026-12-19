// Update checker.
//
// On the main menu, once per game launch, checks whether a newer version is
// out and asks "Update now" or "Later".
// - Free version: reads the latest GitHub release; "Update now" downloads the
//   new .geode into the mods folder and offers to restart.
// - Premium version (built with VERDANT_PREMIUM): reads premium.json from the
//   public repo; "Update now" opens the Gumroad page, where buyers download
//   the new file from their library.

#include "Options.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/async.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;
using namespace verdant;

namespace {

constexpr char kRepo[] = "shahzeenhassan/verdant-menu";

Toggle checkUpdates("check-updates", "Check for Updates", Category::Utility,
    "Tells you on the main menu when a new version is out.", false, true);

bool s_checked = false;

struct UpdateInfo {
    std::string version;
    std::string url;   // .geode download (free) or store page (premium)
    std::string notes;
};

void restartPrompt() {
    createQuickPopup("Update downloaded", "Restart Geometry Dash now to finish updating?", "Later", "Restart",
        [](auto, bool restart) {
            if (restart) utils::game::restart(true);
        });
}

void download(UpdateInfo info) {
    Notification::create("Downloading update...", NotificationIcon::Loading)->show();
    async::spawn(
        [url = info.url] { return web::WebRequest().get(url); },
        [](web::WebResponse res) {
            if (!res.ok()) {
                Notification::create(fmt::format("Update failed (error {})", res.code()), NotificationIcon::Error)->show();
                return;
            }
            auto path = dirs::getModsDir() / (Mod::get()->getID() + ".geode");
            if (auto saved = res.into(path); !saved) {
                Notification::create("Update failed: could not save the file", NotificationIcon::Error)->show();
                return;
            }
            restartPrompt();
        });
}

void offer(UpdateInfo info) {
    auto current = Mod::get()->getVersion();
    auto latest = VersionInfo::parse(info.version);
    if (!latest || !(current < latest.unwrap())) return;

    std::string text = fmt::format(
        "<cg>Verdant Menu{} {}</c> is out (you have {}).",
#ifdef VERDANT_PREMIUM
        " Premium",
#else
        "",
#endif
        info.version, current.toVString());
    if (!info.notes.empty()) {
        auto notes = info.notes.size() > 400 ? info.notes.substr(0, 400) + "..." : info.notes;
        text += "\n\n" + notes;
    }

    createQuickPopup("Update available", text, "Later", "Update now",
        [info = std::move(info)](auto, bool now) {
            if (!now) return;
#ifdef VERDANT_PREMIUM
            web::openLinkInBrowser(info.url);
#else
            download(info);
#endif
        });
}

void check() {
#ifdef VERDANT_PREMIUM
    auto url = fmt::format("https://raw.githubusercontent.com/{}/main/premium.json", kRepo);
#else
    auto url = fmt::format("https://api.github.com/repos/{}/releases/latest", kRepo);
#endif
    async::spawn(
        [url] { return web::WebRequest().userAgent("verdant-menu").get(url); },
        [](web::WebResponse res) {
            if (!res.ok()) return;
            auto json = res.json();
            if (!json) return;
            auto& j = json.unwrap();
            UpdateInfo info;
#ifdef VERDANT_PREMIUM
            info.version = j["version"].asString().unwrapOr("");
            info.url = j["url"].asString().unwrapOr("");
            info.notes = j["notes"].asString().unwrapOr("");
#else
            info.version = j["tag_name"].asString().unwrapOr("");
            info.notes = j["body"].asString().unwrapOr("");
            if (auto assets = j["assets"].asArray()) {
                for (auto& asset : assets.unwrap()) {
                    auto name = asset["name"].asString().unwrapOr("");
                    if (name.ends_with(".geode")) {
                        info.url = asset["browser_download_url"].asString().unwrapOr("");
                        break;
                    }
                }
            }
#endif
            if (info.version.empty() || info.url.empty()) return;
            offer(std::move(info));
        });
}

} // namespace

class $modify(VerdantUpdaterMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;
        if (!s_checked && checkUpdates) {
            s_checked = true;
            check();
        }
        return true;
    }
};
