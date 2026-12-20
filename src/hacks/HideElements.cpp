// v1.1.0 visual features: hide parts of the level and its UI, accurate
// percentage, hide new best.

#include "../core/Options.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;
using namespace verdant;

namespace verdant {
float currentPercent(PlayLayer* pl);
}

namespace {

constexpr auto V = Category::Visual;

Toggle hideAttempts("hide-attempts", "Hide Attempts", V, "Hides the attempt counter in levels.");
Toggle hidePauseBtn("hide-pause-button", "Hide Pause Button", V, "Hides the pause button. Esc still pauses.");
Toggle hideProgressBar("hide-progress-bar", "Hide Progress Bar", V, "Hides the progress bar at the top.");
Toggle hideTestmode("hide-testmode", "Hide Testmode", V, "Hides the \"Testmode\" text when playing from a start position.");
Toggle hideGround("hide-ground", "Hide Ground", V, "Hides the ground and ceiling.");
Toggle hideMiddleGround("hide-middle-ground", "Hide Middle Ground", V, "Hides the middle ground layer.");
Toggle hideBackground("hide-background", "Hide Background", V, "Hides the level background.");
Toggle hideNewBest("hide-new-best", "Hide New Best", V, "Skips the \"New Best\" popup when you die.");

Toggle accuratePercent("accurate-percentage", "Accurate Percentage", V, "Shows decimals on GD's own percentage.");
IntValue percentDecimals("accurate-percentage-decimals", "Decimals", V, "Digits after the point.", 2, 1, 5, "accurate-percentage");

// Shows or hides a node only when the wanted state changes, so GD's own
// visibility rules apply again once a feature is turned off.
void apply(CCNode* node, bool hide, bool& applied) {
    if (!node) return;
    if (hide) {
        node->setVisible(false);
        applied = true;
    } else if (applied) {
        node->setVisible(true);
        applied = false;
    }
}

CCNode* findLabel(CCNode* root, std::string_view text, int depth) {
    if (!root || depth < 0) return nullptr;
    for (auto* child : CCArrayExt<CCNode*>(root->getChildren())) {
        if (auto* label = typeinfo_cast<CCLabelBMFont*>(child)) {
            if (std::string_view(label->getString()) == text) return label;
        }
        if (auto* found = findLabel(child, text, depth - 1)) return found;
    }
    return nullptr;
}

} // namespace

class $modify(VerdantHidePL, PlayLayer) {
    struct Fields {
        bool attempts = false, pause = false, bar = false, fill = false, test = false;
        bool ground1 = false, ground2 = false, mg = false, bg = false;
        CCNode* testmodeLabel = nullptr;
        bool searchedTestmode = false;
    };

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        auto* f = m_fields.self();

        apply(m_attemptLabel, hideAttempts, f->attempts);
        apply(m_uiLayer ? m_uiLayer->m_pauseBtn : nullptr, hidePauseBtn, f->pause);
        apply(m_progressBar, hideProgressBar, f->bar);
        apply(m_progressFill, hideProgressBar, f->fill);
        apply(m_groundLayer, hideGround, f->ground1);
        apply(m_groundLayer2, hideGround, f->ground2);
        apply(m_middleground, hideMiddleGround, f->mg);
        apply(m_background, hideBackground, f->bg);

        if (hideTestmode && !f->searchedTestmode) {
            f->searchedTestmode = true;
            f->testmodeLabel = findLabel(this, "Testmode", 3);
        }
        apply(f->testmodeLabel, hideTestmode, f->test);
    }

    void updateProgressbar() {
        PlayLayer::updateProgressbar();
        if (accuratePercent && !m_isPlatformer && m_percentageLabel) {
            m_percentageLabel->setString(fmt::format("{:.{}f}%", currentPercent(this), percentDecimals.get()).c_str());
        }
    }

    void showNewBest(bool newReward, int orbs, int diamonds, bool demonKey, bool noRetry, bool noTitle) {
        if (hideNewBest) return;
        PlayLayer::showNewBest(newReward, orbs, diamonds, demonKey, noRetry, noTitle);
    }
};
