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
- [ ] No Glow (Optimize) - hide object glow for more FPS
- [ ] Always Trail (Player)
- [ ] Mute Sound Effects (Player)
- [ ] Pause Countdown (Global) - 3-2-1 before resuming
- [ ] No Pulse (Visual) - stop objects pulsing to the music
- [ ] Unlock Shops / Vaults bypass (Bypass)
- [ ] Copy Hack (Creator) - copy any online level
- [ ] Free Scroll (Creator) - scroll past the editor's limits
- [ ] Hide Editor UI (Creator)
- [ ] Zoom Bypass (Creator)
- [ ] Frame Stepper (Practice) - advance the game one frame at a time
- [ ] Macro Record / Play (Replay)
- [ ] Attempt Ghosts / Show Trajectory (Visual)
- [ ] No Orb Rings (Visual) - no ring effect when hitting orbs
- [ ] No Portal Lightning (Visual)
- [ ] Hide Endscreen (Visual) - skip the level complete popup
- [ ] Hide Complete Effects (Visual) - no fireworks at the end
- [ ] No Pulse on Orbs / Pads (Visual)
- [ ] Inverse Input (Player) - clicking releases and releasing clicks (cheat)
- [ ] Uncomplete Level (Utility) - mark the current level as not completed
- [ ] Force Low Detail (Optimize) - always use low detail mode
- [ ] Unfocused FPS (Optimize) - lower FPS while the window is not focused
- [ ] Gravity Arrow (Visual) - arrow showing which way gravity points
- [ ] Coin Tracers (Visual) - lines from the player to secret coins
- [ ] Hide Practice Buttons (Visual) - hide the checkpoint buttons on mobile

- [ ] Rainbow Wave Trail (Player)
- [ ] Custom Icon Glow (Player) - pick a glow color
- [ ] Speedhack Hotkeys (Global) - keys to raise / lower game speed
- [ ] Practice Auto-Checkpoints (Practice) - place a checkpoint every N seconds
- [ ] Death Replay Marker (Visual) - mark where you died last attempt
- [ ] Run Graph (Labels) - small chart of your last 20 runs
- [ ] Level Stats Panel (Labels) - stars, difficulty, object count
- [ ] Hitbox Colors (Visual) - choose hitbox colors
- [ ] Click Sounds (Player) - play a click sound on each input
- [ ] Custom Label Text (Labels) - show your own text
- [ ] Label Rainbow (Labels) - rainbow label text
- [ ] CPS Graph (Labels)
- [ ] Session Best Popup (Visual) - popup when you beat your session best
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

## Done
- [x] v1.0.0: initial release
- [x] v1.1.0: Force Platformer, Solid Wave Trail, No Trail, Swap Player Input, Auto Kill, Hide Attempts, Hide Pause Button, Hide Progress Bar, Accurate Percentage, Hide Testmode, Hide Ground, Hide Middle Ground, Hide Background, Hide New Best, Show Touches, Freeze Attempts, StartPos Switcher, Input Display, Kill Player, Instant Complete
- [x] v1.0.2: Rainbow Icons, Quick Restart, Attempt Timer, Death Tracker, Session Summary
