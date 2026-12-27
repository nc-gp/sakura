# Changelog

Notable changes to Sakura. Entries are grouped by the rework milestones rather than individual commits; see `git log` for full history.

## Unreleased

### Added

- Experimental 3D player preview scaffold in Visuals -> Player -> ESP: renders a static CS 1.6 player model into an offscreen FBO and displays it in the preview panel, falling back to the existing 2D silhouette if FBO creation or model rendering fails. Preview rendering bypasses Sakura studio/chams/light hooks and logs `[preview3d]` diagnostics.
- Lua API expansion: `Entity.*` queries (validity, player/spectator, origin/angles, velocity/basevelocity, hull bounds, health/team/owner/sequence, model name), `Trace.Line` / `Trace.Visible` with `trace_result` fields plus `PM_*` and `CHAR_TEX_*` constants, and velocity/prediction helpers (`LocalPlayer.GetEyePosition`, `LocalPlayer.GetVelocity`, `LocalPlayer.GetBaseVelocity`, `LocalPlayer.PredictOrigin`, `LocalPlayer.IsSpectator`, `Player.GetAngles`, `Player.GetVelocity`, `Player.GetBaseVelocity`, `Player.GetMins`, `Player.GetMaxs`, `Player.PredictOrigin`, `Player.IsSpectator`). Registered the existing `ImGui.Spacing` wrapper and added `examples/lua/trace_esp.lua`.
- `ARCHITECTURE.md` documenting source layout, load/abort flow, hook inventory, frame data flow, config format, Lua runtime and threading.
- `LUA_API.md` plus `examples/lua/menu_window.lua` and `examples/lua/keybind_handler.lua`.
- Structured offset diagnostics with module path/base/size and PE timestamp/checksum fingerprints; startup now validates required offsets/tables and aborts load cleanly instead of killing `hl.exe`.
- Versioned INI configs (`[SAKURA] Version=1`), renamed-key migration, ignored-key logging and malformed-value protection.
- Per-script Lua settings persistence (`scripts/settings/<script>.ini`), including example ESP enable/names/distance and bunnyhop.
- `.gitattributes`, `.editorconfig` and this changelog.
- Standalone x86 unit tests for scan helpers, Vector math, config INI parsing/migration/round-trip helpers, and all configured offset patterns/masks (91 checks).
- Static-analysis baseline in `STATIC_ANALYSIS.md` (MSVC `/W4` + `/analyze`) and loader/source safety fixes from the first pass.
- Static player-hull ESP box option (`Static box`, `visual_box_static`) and triggerbot improvements on `feature/triggerbot-improvements`.
- Alerts option **Missed shot due to spread** (`notifications_missed_shot_spread`, moved from Rage and migrated from legacy `rage_missed_shot_alert`): sends a stackable notification when the center-line shot would hit an enemy but weapon spread pushes the actual shot off target.
- Alerts tab **Test alert** and **Clear alerts** buttons.

### Changed

- Renamed the **Coal** ESP box type to **Brackets** and added the **FadeUp** box type (sharp 1 px black outline, solid bottom edge, vertical sides fading from transparent at the top to full color at the bottom) for both player and world ESP.
- Naming/typo sweep across internal code and docs (`InitializeImGui`, `bPopupOpen`, `changeWindowFocus`, `HookStudioModelRendererFunctions`, `Sakura::Color`, `IsCurWeaponShotgun`, `occurred`, `iMinimum`) and cleaned up stale **Misc -> Config** references to the current **Sakura** / **Lua** tabs. Lua API breaking rename: `LocalPlayer.IsCurWeaponShotGun` -> `LocalPlayer.IsCurWeaponShotgun`.
- Moved per-frame ESP/hitbox accumulators into an owned `Sakura::FrameContext` object (`Sakura::Frame()`) with a single `Reset()` call in `HUD_Frame`; updated all producers/consumers and removed the unused `WorldEspPrev` buffer.
- Redesigned **Misc -> Players** into a full-width panel: a three-mode attack selector with inline explanation, Terrorist/Counter-Terrorist columns with live player cards (name, VIP/Dead tags, per-player Off / No mark / On control), On/Off counts, **Clear marks**, and the **Don't draw players set to Off** toggle. The old cycling mode/player helpers were removed.
- ESP/hitbox accumulators use `std::vector` with moves and reserves instead of per-frame deque copies; hitbox/ESP collection is gated by enabled features.
- Lua callback dispatch is centralized through `Lua::Dispatch`/`DispatchScript`; script reload sets the active script index before top-level execution and drops failed script states.
- Rewrote `README.md` as a player/developer guide with a documentation index; updated `BUILDING.md` with runtime layout and smoke-test steps.
- Alerts use a refined card design with theme-matched default colors, layered shadow, hairline border, glowing accent capsule, bottom remaining-time track and eased slide-in. Regular alerts replace the previous regular alert, while only **Missed shot due to spread** stacks (capped at 8 cards); formatting/timing are safe, `No background` renders clean text-only toasts, and the Alerts tab has Test alert/Clear alerts buttons. Config version 2 migrates untouched v1 gray/white notification colors to the theme palette.
- Extracted pure config INI parsing/migration helpers into `config_ini.h/.cpp` so `cvar.cpp` and the x86 tests share the same validation, rename/removed-key and legacy color migration logic.
- Removed all `XorStr` string obfuscation: 2,757 encoded literal expressions across 20 source files were decoded byte-for-byte into plain string literals, and `sakura/libs/xor/xorstr.h` plus its include project/filter entries were deleted. Config paths, cvar/menu strings and Lua/offset messages are now grep-visible with identical runtime values.

### Fixed

- Crash when injecting into an already-running map (including after Unload + re-inject): `CSequences::Update` dereferenced `client_static` before the `Netchan_TransmitBits` hook had resolved it. Sequence tracking and fakelatency now guard against a null `client_static` until the hook supplies it.
- Lua settings were loaded into a temporary copy during reload and never reached the registered script; saved settings could overwrite earlier keys.
- Offset resolution no longer shows a `MessageBox`/`ExitProcess(0)` on missing signatures.
- Removed hidden hardcoded offsets; engine/studio layout candidates are named, validated and logged.
- Autoroute bounds validation, missing `pmove`/leaf/loader-handle null checks, and loader snapshot handle cleanup.
- Health ESP improvements: sound-based damage estimation now uses the active weapon's base damage, range falloff and hit-sound type/armor multipliers (flesh, kevlar, helmet, headshot), with pain-sound de-duplication, proper death/spawn resets and a refreshed bar with a dark track, immediate red→yellow→green HP fill, delayed ghost-damage trail and shadowed HP number. Removed geometric shot-hit health mutation; refactored sound ESP into shared ring/box helpers with consistent lifetimes and safer segment handling.
- Inline color controls for feature rows: compact per-row color swatches with click-to-edit pickers, right-click rainbow toggling, animated rainbow previews and popup rainbow checkbox; all feature colors (Player/Local/World/Removals, Backtrack, Route, Alerts) are inline, the top-level Colors tab and `menu_colors_tab` sources were removed, and menu theme presets/colors moved under Visuals → Menu.
- Inline keybind pills on feature rows: click to bind/rebind, right-click to clear, Esc to cancel and restore, one capture at a time, capture cancellation when closing the menu, and amber conflict warnings with a yellow dot plus tooltip listing other features using the same key; all feature keys (Movement, Speedhack, Third person, Rage fire, Legit fire, Triggerbot) are inline, leaving only the global Menu Key on Misc → Keys.
- New top-level **Sakura** and **Lua** tabs. Sakura contains Theming (background opacity, theme presets and all menu colors moved from Visuals → Menu), **Effects** (moved weather controls), Global (Menu Key + Unload), and a redesigned HTML-style Config manager (config list with Loaded/Default tags, create, load, save current settings, make default, reload from disk, two-click delete disabled for loaded/default configs, auto-save checkbox). Lua contains Reload Lua and inline script management (script list + selected script On Menu Render panel) replacing the separate `Sakura - Lua Scripts` window, with custom menu-styled immediate widgets for Lua's Checkbox/Button/Slider/Combo/Color/KeyBind bindings (including rounded menu-style Reload Lua/script buttons). Config auto-save uses the animated menu toggle switch, and Unload moved from Sakura → Global to a red footer button. Reworked menu weather into a frame-rate-independent particle system with soft snow/depth-styled rain streaks and clean state resets. Removed Misc Keys/Config/Info pages, fixed default-config persistence, and added `Config::Delete`.
- Removed built-in **Chat spammer**, **Name stealer** and **Kill sound** features, their cvars/menu pages/sound assets hooks and project files (old config keys are ignored via `kRemovedCvars`). Added Lua replacements in `examples/lua/chat_spammer.lua`, `name_stealer.lua` and `kill_sound.lua`; the Lua kill sound template loads `assets/sounds/kill.wav` from the Sakura folder.
- Completed static-analysis cleanup: `/W4` and `/analyze` are clean for first-party code (0 findings), vendored sources/headers are isolated, `C26495` struct members are initialized, the legacy loader `GetVersionEx` probe is documented, the last project-wide `C4244` suppression was removed after fixing 352 legacy numeric conversions across 33 files, and all blanket warning suppressions were removed from `client.h`.
- Fixed `Esp::Player::DrawReload` call argument order (index/sequence/x/y) uncovered during the numeric-conversion cleanup.
- Local bullet trace now prefers the captured firing-command view angles (with punch) instead of visual server event angles, so the beam and missed-spread alert follow the real shot direction while silent aim leaves the client camera stationary.
- Improved bullet trace endpoints: clip against rotated enemy studio hitboxes when available (`PlayerAim`, shared `RayIntersectsHitbox` with triggerbot), otherwise fall back to the player hull AABB. The trace follows the engine's actual shot arguments so silent aim/nospread/spread stay accurate; temporary per-shot `[bullet]` debug logging was removed.

## Earlier rework milestones

- Menu grouped layouts, animations/theming polish and loader animation alignment.
- Small TODO fixes: bhop scroll pulse, local copy for `HUD_ProcessPlayerState`, renderer fallback module sizes, complete unload symmetry.
- Build hardening: standalone project includes, removed misleading x64 configurations, loader links `d3d11.lib` from the Windows SDK, `BUILDING.md` added.
- Config robustness: bounded config names, fixed config counting, clamped selected config index.
- Safety fixes: bounded log/string formatting, Lua error format-string fix, user-message lookup and hook guard fixes.
- Lua `CreateBeamPoint` optional-argument wrapper and beam lifetime clamp; anti-screenshot duplicate snapshot fix; Perfect Silent FOV fix.
