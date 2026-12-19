// Bypass features: unlock icons and colors, character filter.
// These only change what your own game shows and allows locally.

#include "../core/Options.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCTextInputNode.hpp>
#include <Geode/modify/GameManager.hpp>

using namespace geode::prelude;
using namespace verdant;

namespace {

constexpr auto B = Category::Bypass;

Toggle unlockIcons("unlock-icons", "Unlock Icons", B, "Lets you pick every icon and color in the icon kit.");
Toggle charFilter("char-filter-bypass", "Character Filter Bypass", B, "Lets text boxes accept any character.");

constexpr char kAllChars[] =
    " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~";

} // namespace

class $modify(VerdantBypassGM, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (unlockIcons) return true;
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (unlockIcons) return true;
        return GameManager::isColorUnlocked(id, type);
    }
};

class $modify(VerdantBypassInput, CCTextInputNode) {
    void setAllowedChars(std::string filter) {
        CCTextInputNode::setAllowedChars(charFilter ? std::string(kAllChars) : filter);
    }
};
