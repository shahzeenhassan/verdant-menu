# Verdant Menu

A Geode mod menu for Geometry Dash 2.2091 (Geode v6.1.0), drawn with ImGui
in a multi-column green layout. See `about.md` for the feature list.

## Building
Push to GitHub: the workflow in `.github/workflows/build.yml` builds for
Windows, macOS, iOS and Android and uploads a combined `.geode` file as the
"Build Output" artifact. A green build of `main` also publishes a GitHub
release for the version in `mod.json`, if that version has no release yet.

To build locally you need the [Geode SDK and CLI](https://docs.geode-sdk.org/getting-started/):

```bash
geode build
```

## Adding a feature
Every feature is a static option declared next to its hook, so nothing else
needs editing. For example:

```cpp
#include "../core/Options.hpp"
#include <Geode/modify/GJBaseGameLayer.hpp>

static verdant::Toggle noShake("no-shake", "No Shake", verdant::Category::Visual, "Turns off camera shake.");

class $modify(GJBaseGameLayer) {
    void shakeCamera(float d, float s, float i) {
        if (noShake) return;
        GJBaseGameLayer::shakeCamera(d, s, i);
    }
};
```

Pass `cheat = true` (5th argument of `Toggle`) for anything that makes a level
easier: safe mode then covers it automatically.

## Weekly updates
`ROADMAP.md` is the queue: each week the next seven features are built, checked
off, added to `changelog.md`, and the version in `mod.json` is bumped; CI then
publishes the release on its own.
