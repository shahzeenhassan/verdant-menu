# Weekly feature roadmap

Every week, the next **seven** unchecked features below are built, checked off,
added to `changelog.md` and released as a new minor version (v1.1.0, v1.2.0, ...).
Exception: the first weekly update (to v1.1.0) adds **twenty**.
Add ideas to the end of the list at any time.

Rules for every feature:
- One `Toggle` (plus optional child values) declared in a file under `src/hacks/`.
- Anything that makes a level easier is created with `cheat = true`, so safe mode covers it.
- Only hook functions that `geode-sdk/bindings` binds on every platform (Windows, macOS, iOS, Android), or guard with `#ifdef`.

## Queue

- [ ] Hitbox Colors (Visual) - choose hitbox colors
- [ ] Click Sounds (Player) - play a click sound on each input
- [ ] Custom Label Text (Labels) - show your own text
- [ ] Attempt Counter Reset (Utility)
- [ ] Practice Run Timer splits (Labels)
- [ ] Menu Themes (Global) - extra menu color themes
- [ ] Per-level Notes (Utility) - write notes for each level
- [ ] Favorite Levels list (Utility)
- [ ] Startup Sound Mute (Optimize)
- [ ] Auto Quality on Low FPS (Optimize)
- [ ] Death Heatmap bar (Visual) - deaths drawn on the progress bar
- [ ] Jump Counter per Run history (Labels)
- [ ] Unlimited Practice Checkpoints display (Practice)
- [ ] Trail Length control (Player)
- [ ] Noclip Death Flash (Visual) - screen tint when noclip saves you
- [ ] Hide Level Name on Pause (Visual) - cleaner pause screen
- [ ] Percentage on Death Popup (Visual) - shows the % you died at in big text
- [ ] Attempts This Session label (Labels)
- [ ] Total Time in Level label (Labels) - all attempts added up
- [ ] Hide Coins (Visual) - hide collected coin effects
- [ ] Hide Particles on Death (Visual)
- [ ] Practice Exit Confirm (Practice) - ask before leaving practice mode
- [ ] Restart Confirm (Global) - ask before restarting a long run
- [ ] Menu Opacity (Global) - make the menu see-through
- [ ] Compact Menu (Global) - smaller rows to fit more on screen
- [ ] Favorites Window (Global) - pin your most-used features in one window
- [ ] Feature Presets (Global) - save and load sets of toggles
- [ ] Label Background (Labels) - dark box behind labels for readability
- [ ] Label Font Size per Label (Labels)
- [ ] Highest Percent This Session label (Labels)
- [ ] Death Counter label (Labels) - deaths this session in this level
- [ ] Auto Pause on Focus Loss (Global)
- [ ] Hide Cursor in Levels (Global)
- [ ] Mute Music in Practice (Practice)
- [ ] Speed Presets (Speedhack) - one-click 0.5x, 0.75x, 1.5x, 2x

## Done
- [x] v1.3.0: No Orb Rings, Custom Icon Glow, Death Marker, Run Graph, Label Rainbow, CPS Graph, Session Best Popup
- [x] v1.2.0: No Glow, Mute Sound Effects, Hide Practice Buttons, Auto Checkpoints, Level Stats, Gravity Arrow, Speedhack Hotkeys
- [x] v1.0.0: initial release
- [x] v1.1.0: Force Platformer, Solid Wave Trail, No Trail, Swap Player Input, Auto Kill, Hide Attempts, Hide Pause Button, Hide Progress Bar, Accurate Percentage, Hide Testmode, Hide Ground, Hide Middle Ground, Hide Background, Hide New Best, Show Touches, Freeze Attempts, StartPos Switcher, Input Display, Kill Player, Instant Complete
- [x] v1.0.2: Rainbow Icons, Quick Restart, Attempt Timer, Death Tracker, Session Summary

## Later (need testing in the game)
- Free Scroll: editor camera limits need testing in the game
- Hide Editor UI: GD already has a hide-UI button; low value
- Zoom Bypass: editor zoom limits need testing in the game
- Frame Stepper: needs pausing the game loop safely; test in game
- Macro Record / Play: a full input recorder; big feature, needs testing
- Attempt Ghosts / Show Trajectory: needs a physics simulation; big feature
- No Portal Lightning: the lightning function can't be hooked on Windows
- Hide Endscreen: skipping the end screen may leave you stuck; test in game
- Hide Complete Effects: may break the end-of-level sequence; test in game
- No Pulse on Orbs / Pads: no clean hook found yet
- Inverse Input: start-of-attempt state needs testing in the game
- Uncomplete Level: edits save data; too risky without testing
- Force Low Detail: GD's low detail setting needs testing to force safely
- Unfocused FPS: no hook for the window regaining focus
- Coin Tracers: needs world-to-screen drawing; test in game
- Rainbow Wave Trail: the wave trail has no simple color setting

## Skipped
- Always Trail: GD turns the trail on and off itself; forcing it needs in-game testing
- Pause Countdown: pausing interacts with GD's scheduler; needs in-game testing
- No Pulse: no clean hook found for the pulse values
- Unlock Shops / Vaults bypass: touches many save-data checks; too risky
- Copy Hack: left out to respect creators' copy settings
