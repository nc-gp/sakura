# Sakura — Rework & Learning TODO

Living roadmap for continuing/understanding/reworking Sakura.
Status legend: `[ ]` todo, `[~]` investigate, `[x]` done.
Effort: **S** = <1h, **M** = half day, **L** = multi-day/risky.
Priority: **P0** = blocks build/run or causes crashes; **P1** = correctness/safety; **P2** = architecture/maintainability; **P3** = polish/features.

Latest analysis baseline: commit `7824c59` (2023-07-14), 163 source files, ~24.5k lines (excluding submodules).

---

## 0. How to read this codebase (learning path)

Suggested order when opening the project:

1. `sakura/source/main.cpp` — DllMain -> `Load()` init thread -> `Unload()`. Shows every subsystem that exists.
2. `sakura/source/client.cpp` + `client.h` — the big switchboard: `CL_CreateMove`, `HUD_Frame`, `V_CalcRefdef`, `HUD_AddEntity`, `CL_Move`, speed/packet helpers.
3. `sakura/source/offsets/offset.cpp` — pattern scanner `AutoOffset`; explains how game addresses are found.
4. `sakura/source/gui/gui.cpp` + `guiwindow.cpp` — ImGui bootstrap on `wglSwapBuffers`, overlay draw order, W2S.
5. `sakura/source/config/cvar.cpp` + `cvar.hpp` — the `cvar` god-struct, registration and INI save/load.
6. One vertical slice: `features/aimbot.cpp` -> `features/rage/raim.cpp` -> `features/rage/nospread.cpp`.
7. Lua: `features/lua/luabind.cpp` (`Reload`, `Init`, `RegisterCallBack`) and one dispatch site in `client.cpp` / `gui.cpp`.
8. Loader: `sakura/loader/main.cpp` -> `menu.cpp` -> `injector.cpp`.

Trace of one frame (useful mental model):
`HUD_Frame` clears per-frame deques/sets skins -> `CL_CreateMove` runs gameplay features + `On Create Move` Lua -> render hooks gather entities/sounds -> `wglSwapBuffers` draws ImGui overlay/menu -> `HUD_Redraw` sets `HudRedraw` heartbeat.

---

## P0 — Build & baseline (do first)

- [x] **Fix loader link dependency (S).** Done: `loader.vcxproj` now links `d3d11.lib` from the Windows SDK (Release + Debug). `sakura/loader/loader.vcxproj` links `$(DXSDK_DIR)Lib\x86\d3d11.lib`, failing with `LNK1181: cannot open Lib\x86\d3d11.lib` when the legacy DirectX SDK (June 2010) is absent. `d3d11.lib` is in the modern Windows SDK; drop `$(DXSDK_DIR)` and link `d3d11.lib` normally (update README "How To Use" accordingly).
- [x] **Confirm cheat DLL builds.** `MSBuild sakura.sln /t:sakura /p:Configuration=Release /p:Platform=x86` succeeds with VS2022 v143 (~57s), output `sakura\sakura\sakura.dll`.
- [x] **Make project files buildable without the .sln (S).** Done: include paths now use `$(ProjectDir)`; both `.vcxproj` files build standalone (verified Release/Win32). Building `sakura.vcxproj` directly fails on `#include "imgui.h"` because `AdditionalIncludeDirectories` uses `$(SolutionDir)`. Use `$(ProjectDir)..\..\imgui` etc. (or a `Directory.Build.props`) and verify both projects build standalone.
- [x] **Fix misleading platform mapping (S).** Done: removed `Debug|x64` / `Release|x64` from `sakura.sln`. Solution has `Debug|x64` / `Release|x64` entries pointing at Win32 configs; remove them or make it fail loudly so nobody thinks there is an x64 build.
- [x] **Add BUILDING.md (S).** Done: prerequisites, MSBuild commands, output layout, smoke checklist. Prereqs (VS2022 "Desktop development with C++", x86 toolchain, git recursion), exact build commands, output layout `sakura\sakura\{sakura.dll,sakura.exe,assets,configs,scripts}`, runtime requirements (Steam CS 1.6, OpenGL renderer, injected by loader).
- [x] **Throwaway smoke checklist (S).** Done: "Running / manual smoke test" section in `BUILDING.md`. Document how to verify a build on a real game install: inject -> `sakura.log` has init lines -> menu opens with `gui_key` -> unload cleanly returns to vanilla game.
- [~] **Audit runtime asset expectations (M).** Progress: `examples/lua/` now ships three example scripts and `README.md`/`BUILDING.md` document the runtime layout; missing optional skin assets are already logged and skipped. Remaining: add a drop-in `resources/` template (default config file, route example) and audit any remaining optional-file paths.
- [x] **Remove unused `xorgen-2023` submodule (S).** Done: `git rm` from `.gitmodules` and working tree; the remaining `XorStr` template header was also removed in the later plain-string cleanup.
- [x] **Check redundant `libs/lua54.lib` (S).** Done: removing it from the linker inputs still links successfully (Lua is compiled from the submodule), so the prebuilt lib was deleted. The project compiles `lua/*.c` from the submodule *and* links prebuilt `lua/libs/lua54.lib`. Confirm whether the lib is needed; prefer one source of truth (submodule or lib) to avoid version mismatch.

---

## P1 — Safety, correctness & bugs

### Crash / memory-safety hardening
- [x] **Replace unsafe string code (M).** Done for `helpers/log.cpp` (bounded `vsnprintf`, `std::string` path, fixed overlapping buffer). Follow-up: remaining `sprintf` calls in `skins.cpp`/menu code. `helpers/log.cpp`: `vsprintf` into fixed `char[256]`, `strcat`/unsafe `strcpy` into `char[600]`, and `sprintf(buf, "%s%s", buf, "\n")` (overlapping src/dst). Use `std::string` + `vsnprintf`/format helpers.
- [x] **Fix format-string bug in `Sakura::Lua::Error` (S).** Done: logs via `Log::File("%s", buf)`, console via `Console("%s", buf)`. `log.cpp:48` builds a message in `buf` then calls `Sakura::Log::File(buf)`, treating the message as the format string (Lua error text with `%` can crash/corrupt). Call `Log::File("%s", buf)`.
- [x] **Bound user-message buffer copies (S).** Done in `usermsg.cpp` (`snprintf` server name, `strncpy_s` map name) and `skins.cpp` (`CurrentMap`/`CurrentServerName`). `usermsg.cpp`: `ResetHUD` does `strcpy(currentMap, g_Engine.pfnGetLevelName())` into `char[100]`; `ServerName` uses `sprintf` into `sServerName[256]`. Use `strncpy_s`/bounded `snprintf`.
- [x] **Fix user-message lookup bugs (S).** Done: `ByName` walks the full list and returns `nullptr`; `HookMsg` validates before swapping and returns a value on error. `Sakura::Message::User::ByName`: loop `while (Ptr->next)` never inspects the last node, and on failure zeroes the last node's `pfn`. `HookMsg` has no return on error path. Rewrite as a clean lookup returning `nullptr` + check in `Hook()`.
- [x] **Immediate `Error()` exit is hostile (M).** Done: removed `MessageBox`/`ExitProcess` from offset resolution. `AutoOffset::ReportFailure` records structured diagnostics (offset name, detail, pattern hex/mask, module path/base/size, PE timestamp/checksum) and logs them; `Load()` validates every required offset/table/usermsg hook and aborts cleanly (restores tables/hooks/patches, logs summary, unloads the DLL) instead of killing `hl.exe`. Optional patches (interpolation, sky texture, SteamID call) are logged as non-critical and skipped; `OpenGL::Hook` returns false on wrong renderer and load refuses cleanly.
- [x] **Verify `HUD_ProcessPlayerState` (S).** Done: hull normalization is deliberate for prediction; it now edits a local copy of `src` and passes that to the original function instead of casting away `const`.
- [x] **Fix dead fallback logic in `GetRendererInfo` (S).** Done: fallback sizes now switch on `HLType` (was switching on the zero `HwSize`).
- [x] **Make `Unload()` complete & symmetric (M).** Done: verified `Unload()` restores the `g_pStudio`/`g_pClient`/`g_pEngine`/`g_pInterface` tables, `g_pStudioModelRenderer`, `Hooks::RestoreAll()` (detours, user-message hooks, Steam call patch, interpolation patches), sound/Lua/ImGui shutdown, and the window procedure. Still smoke-test unload in-game per BUILDING.md.

### Known bugs from README (fix or close)
- [x] **Perfect Silent FOV doesn't work** (S/M) — done: `Sakura::Aimbot::AngleBetween` converted radians with `M_PI / 180` instead of `180 / M_PI`, so the FOV comparison was always true and the slider had no effect; it now returns degrees and clamps the dot product. Renamed the "FOV (not working yet)" menu label to "FOV".
- [x] **`CreateBeamPoint` broken from Lua** (M) — done: bound a raw `lua_State*` wrapper (`CreateBeamPointLua`) that accepts the optional arguments (LuaBridge ignored C++ defaults, so fewer than 9 args errored), raises the default lifetime from `0.001s` to `0.1s` and clamps very short lifetimes to `0.05s` so beams survive until the next frame when called from Lua render callbacks; engine `R_BeamPoints` argument order was already correct.
- [x] **Anti-screenshot takes the first snapshot twice** (M) — done: `CanMakeScreen` started `true`, so the first `Run()` after a request fired the original snapshot immediately and again after the frame skip. Requests now reset `CanMakeScreen`/`SkippedFrames`, pending `Type` is checked explicitly and cleared after use, and disabling anti-screenshot restores visuals/`cl_minmodels` cleanly.
- [x] **Implement Lua Save/Load settings** (M) - Done: per-script settings persisted to `scripts\settings\<script>.ini`, `Settings.Save/Load Int/Float/Bool` bound, values loaded before the script runs, `currentScriptIndex` tracked during initial load and callback dispatch, and the example script persists ESP enable/names/distance and bhop. Fixed: scripts were copied into `scripts` before `LoadSettings()`, so loaded values never reached the registered script; failed scripts now pop their dead state; Settings.Save guards missing script context.
- [x] **Bhop scroll emulation TODO** (S) - Done: jumps are now a single `+jump` pulse followed by a released command, emulating a mouse-wheel tick so consecutive commands never hold `IN_JUMP` (oldbuttons no longer blocks landing jumps).

### Config robustness
- [x] **Bounds-check `Config::SelectedConfig` (S).** Done in `Config::GetCurrent()` (clamps to `default.ini` and logs). `GetCurrent()` does `List[SelectedConfig]` unchecked; stale `assets/config.sakura` index can go out of range. Clamp/validate on load.
- [x] **Fix `Config::GetAll` counting bug (S).** Done: resets list/count, skips non-INI entries before counting. `ConfigCount++` runs for every entry before checking `.ini` extension; also recursive iterator assumes directory exists. Count/list only real config files and handle errors.
- [x] **Sanitize config names (S).** Done: `GetSakuraDir` rejects null/empty, `..`, path separators and invalid filename chars, logs and returns empty path. `GetSakuraDir` returns a junk string for names containing `..`; validate file names explicitly and log failures.
- [x] **Config versioning + migration (M).** Done: saved configs now start with `[SAKURA]\nVersion=1`; `Config::Load` reads the version, migrates legacy/unversioned configs (including the old menu placeholder colours), maps known renamed keys (`legit_autoscope` -> `legit_fastzoom`), logs ignored removed/unknown cvars (including old per-weapon `legit[N].flash_check*`), keeps defaults for newly added/missing keys, rejects invalid float values instead of silently zeroing them, and `LoadCvar` clears the cvar registry before re-init.

---

## P2 — Architecture & maintainability rework

### Split the monolith
- [ ] **Break up `client.h` (L).** Single header includes ~80 feature headers + all engine headers; every source depends on everything. Split into topic headers (`engine_types.h`, `hooks.h`, `features.h`, `sdk/*`) and use per-module includes or a PCH for build speed. Measure full/incremental build times before/after.
- [ ] **Introduce explicit feature modules/lifecycle (L).** Replace ad-hoc calls in `CL_CreateMove`/`HUD_Frame`/`HUD_Redraw` with `IFeature { Init, OnCreateMove, OnFrame, OnRender, Shutdown }` (or simple registration arrays) so order is explicit and features are self-contained. Start with one low-risk feature (e.g. `AntiAfk` or `BulletTrace`) as a pilot.
- [x] **Centralize hook management (M).** Done: `helpers/hooks.h/.cpp` registry (`Hooks::Attach`, `Hooks::Patch`, `Hooks::RestoreAll`) owns Detours hooks and byte patches. `main.cpp`, `opengl.cpp`, `usermsg.cpp` and `PatchInterpolation()` use it; `RestoreAll()` runs on unload. Client/engine function-table swaps are still restored manually in `Unload()`.
- [x] **Deduplicate Lua callback dispatch (M).** Done: all dispatch sites use `Lua::Dispatch(type, ...)`/`DispatchScript` with a single error policy (log the Lua error and clear that script's callbacks); the Scripts-tab pane intentionally dispatches `DispatchScript` for only the selected script.
- [x] **Encapsulate per-frame ESP/hitbox accumulators (M).** Done: added `Sakura::FrameContext` (`features/frame_context.h/.cpp`) owning `PlayerAim`, `PlayerEsp`, `WorldEsp`, `WorldBone`, `WorldHitbox`, `PlayerBone`, `PlayerHitbox` and `PlayerHitboxNum`; `Sakura::Frame().Reset()` is called once in `HUD_Frame`, and producers/consumers access the context instead of free globals. Removed the unused `WorldEspPrev` buffer.
- [ ] **Refactor `Lua::LuaScripts` lifetime (M).** Raw `lua_State*` stored in a vector by value without RAII; add move-only wrapper with destructor / explicit close, avoid copying callback maps with `LuaRef` tied to a state.

### Configuration system rework
- [ ] **Typed cvar registry (L).** Today every setting is a raw `float` (`cvar.hpp`, ~700 fields; colors are `float[4]`; menu widgets and Lua bind directly to fields). Introduce a registry with name, type (bool/int/float/color/keybind/enum/string), default, min/max, description, and serialization hooks. Keep legacy field access via references/aliases to limit churn.
- [x] **Remove `XorStr` from cvars/Lua/offsets/UI (L).** Done: decoded all 2,757 `XorStr` expressions across 20 files into plain string literals byte-for-byte, removed `sakura/libs/xor/xorstr.h` and its include/project/filter references. Config-related strings (`.ini`, `\configs\`, `\assets\`, `config.sakura`, `default.ini`, keys/log text) keep identical runtime values, `/W4` compiles cleanly, and all 48 tests pass.
- [ ] **Single source of truth for defaults & UI metadata (M).** Defaults live in `cvar.cpp` `init()`, labels/menu layout in `menu_*_tab.cpp`, config keys generated from obfuscated names. Derive labels/tooltips from registry where practical to reduce drift.

### Offsets & game-version support
- [ ] **Named offset/pattern table + diagnostics (M).** Progress: `OffsetLayout` documents engine/studio candidate slots per build, and `AutoOffset::ReportFailure` records structured diagnostics (name, pattern/mask, module fingerprint, critical flag). Remaining: give every pattern finder a stable ID/description and consolidate per-build signature profiles into one table.
- [x] **Remove hidden hardcoded offsets (M).** Done: `main.cpp` now resolves `client_state` through `AutoOffset::FindClientState()` (validated + critical diagnostic instead of `g_Engine.GetEntityByIndex + 0x19`). All opcode/operand offsets in `offset.cpp` are named constants in `OffsetLayout`; `EngineFuncs`/`StudioFuncs` use documented build-layout candidate tables (`Initialize+0x22/+0x1C/+0x1D/+0x37`, `HUD_GetStudioModelInterface+0x30/+0x1A`) with module-range validation and layout logging. Documented target profile: Steam CS 1.6 `PatchVersion 1.1.2.7` (`hw.dll` ts `0x5F3D8DCC`, `client.dll` ts `0x5F28CDE0`; see `BUILDING.md`). Added range checks before dereferencing resolved pointers.
- [x] **Signature/offset unit tests or fixtures (M).** Done: added `tests/offset_tests.vcxproj` + `tests/offset_tests.cpp` (x86 console tests, buildable standalone or via `sakura.sln`; `tests/run_tests.ps1` builds and runs). Validates `FindPattern` (masked + exact, embedded NULs, offsets, wrong-match/reversed-range cases), `Absolute`, `FindReference` (5-byte match), CompareMemory wildcard, Vector math, and parses all 11 `PCHAR pattern/mask` pairs in `offset.cpp`. Tests exposed and fixed: mask-driven pattern length (embedded `\x00`), 4-byte `FindReference` compare truncation, CL_Move mask length, FindUpdateScreen trailing mask wildcard.
- [x] **Document supported builds & renderer constraints (S).** Done: section in `BUILDING.md` (CS 1.6 32-bit, OpenGL only, offset scanner targets Steam/legacy; exact build numbers still to be recorded from testing). `OpenGL` only (`OpenGL::Hook` errors otherwise), Steam CS 1.6 `hl.exe` + legacy builds; write exact tested version/build numbers.

### Modernization
- [ ] **Dependency policy (S/M).** Pinned: Detours, ImGui `1.89.5 WIP`, Lua `5.4.5`, LuaBridge 0.2.2b-era. Add `.gitmodules` notes / `DEPENDENCIES.md`, decide upgrade cadence; test ImGui upgrade separately since menu_widgets.cpp is a fork of ImGui internals (`menu_widgets.cpp` contains copied ImGui widget code marked FIXME-OPT).
- [x] **Static analysis baseline (S).** Done: enabled MSVC `/W4` for `sakura.vcxproj` and `loader.vcxproj`, ran `/analyze`, recorded baseline counts and issues in `STATIC_ANALYSIS.md`, and fixed the first batch (autoroute bounds, null checks, uninitialized pointer, snapshot handle double-close, loader proc validation, etc.).
- [x] **Clean up remaining static-analysis /W4 warnings (M).** Done: initialized remaining `C26495` members, fixed `/W4` C4100/C4389/shadowing/C4239/C4189/C5321/C4005/C4715 findings, isolated vendored sources/headers so both `/W4` and `/analyze` report zero first-party findings, and removed the final project-wide `C4244` suppression after fixing all 352 legacy numeric conversions explicitly across 33 files (plus fixed the `DrawReload` argument order bug found by type-check warnings).
- [ ] **Lightweight CI (M).** A GitHub Actions Windows runner can build `sakura.dll` (x86 Release; Win SDK has everything except legacy DXSDK). Loader will build after the DXSDK fix. Runtime tests need the game and stay manual.
- [ ] **Tests for pure logic (M).** Progress: Vector/Vector2D math tests and config INI round-trip/migration tests exist in `tests/offset_tests.cpp` (91 checks total; config helpers extracted to `config_ini.h/.cpp`). Remaining: QAngle/angle helpers, SteamID/CRC helpers, Lua wrapper helpers.
- [x] **Define thread model (S).** Done: documented in `ARCHITECTURE.md` (game thread runs hooks/features/ImGui; `Load()` worker performs init and waits on `Sakura::Unloading`; no asynchronous config/Lua/logging work).

---

## P3 — Code quality & docs

- [x] **Naming/typo sweep (M).** Done: renamed internal typo identifiers (`InistalizeImgui` -> `InitializeImGui`, `popoup` -> `bPopupOpen`, `changewindowfocus` -> `changeWindowFocus`, `HookStudiModelRendererFunctions` -> `HookStudioModelRendererFunctions`, `Sakura::Colors` -> `Sakura::Color`, `IsCurWeaponShotGun` -> `IsCurWeaponShotgun`, `iMinimium` -> `iMinimum`, `occured` -> `occurred`) and fixed stale menu-path references in docs. Left third-party/SDK ABI names (such as `screenfade_t`) untouched.
- [x] **Add ARCHITECTURE.md (M).** Done: added `ARCHITECTURE.md` covering source layout, loader/DLL startup and abort flow, swapped function-table/detour/byte-patch hook inventory, per-frame data flow, config versioning, Lua runtime, threading assumptions and risk constraints.
- [x] **Add LUA_API.md + example scripts (M).** Done: added `LUA_API.md` (callbacks, types, namespaces, constants, Settings persistence, limitations) and example scripts: `examples/lua/example.lua` (W2S ESP box/settings/bhop), `menu_window.lua` (floating window), `keybind_handler.lua` (key events). `CreateBeamPoint` and Settings fixes are documented.
- [x] **Clean up README (S).** Done: rewrote `README.md` with a documentation index, feature summary, player guide (requirements, usage, runtime folder layout, configs, Lua, troubleshooting), developer guide links, credits/license; fixed known-bugs/to-do wording and linked `BUILDING.md`/`ARCHITECTURE.md`/`LUA_API.md`.
- [x] **Housekeeping (S).** Done: added `.gitattributes`, `.editorconfig` and `CHANGELOG.md` summarizing rework milestones.
- [ ] **Feature backlog (post-rework, unprioritized):** improve UI customization colors/layout, per-weapon settings presets, route editor UX, Lua API coverage (further additions beyond entities/trace/prediction), script hot-reload trigger, FPS/perf profiling of ESP/chams/skins, better logging levels and crash dumps.
- [x] **Bullet trace endpoint follow-up (M):** done: the `EV_HLDM_FireBullets` hook still traces the oxware-style path with `PM_TraceLine`, but now clips against exact rotated studio hitboxes from `PlayerAim` (shared `RayIntersectsHitbox` helper, collected while bullet trace is enabled) with the hull AABB fallback for unrendered players. Tracing uses the actual shot arguments so silent aim, nospread and spread follow the real bullet path without modifying gameplay state; temporary per-shot `[bullet]` debug logging is removed.

---

## Risk notes (read before refactoring)

- **Version coupling / no live test harness:** pattern offsets and engine struct layouts are hardcoded for specific CS 1.6 builds. Refactors must preserve binary layouts passed to the game (`halflife/*`, `StudioModelRenderer_t`, `CBasePlayerWeapon` field offsets in `helpers/weapons.cpp`); never reorder those structs casually.
- **Assembly/naked hooks:** `features/visuals/chams/studiomodelrender.cpp` uses MSVC x86 inline asm/naked functions and manual vtable/pointer gates. Keep 32-bit only; test studio rendering after changes.
- **Config compatibility:** existing configs are versioned INI files (`[SAKURA] Version=1`, `[CVAR] name=float`). Any schema/rename change must bump `kConfigVersion` and add a migration case; legacy unversioned files must keep loading.
- **Injected environment:** crashes happen inside a live game process; prefer small commits, log to `sakura.log`, and always verify load + unload symmetry.

---

## Suggested first 5 tasks (small, safe, high learning value)

1. Loader `d3d11.lib` fix + verify both exes build and land in `sakura\sakura\`.
2. Fix project include paths so building `sakura.vcxproj` standalone works; write BUILDING.md.
3. Fix `ByName`/`HookMsg` + log/format-string/unsafe string issues (P1 small bugs).
4. Add the centralized `Lua::Dispatch` helper and convert one dispatch site (e.g. `usermsg.cpp` ResetHUD) — learns the Lua/event plumbing.
5. Implement Lua `Settings` Save/Load end-to-end (registry storage + bindings + test script) — closes a README to-do and teaches config/Lua integration.
