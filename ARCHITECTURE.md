# Architecture

Sakura has two 32-bit Windows binaries:

- **`sakura.exe`** — the injector/loader (Win32 + Direct3D 11 ImGui UI). It locates `hl.exe`, injects the DLL and provides the pre-injection menu.
- **`sakura.dll`** — the in-game cheat DLL. It loads only into a 32-bit Counter-Strike 1.6 process running the **OpenGL** renderer.

Runtime requirements, the tested game build fingerprint and build instructions live in [BUILDING.md](BUILDING.md). Lua scripting is documented in [LUA_API.md](LUA_API.md).

## Source map

```
sakura/
  source/
    main.cpp                DLL entry, Load()/Unload(), graceful AbortLoad()
    client.cpp / client.h   engine function-table swaps, per-frame glue, feature includes
    offsets/                AutoOffset pattern scanner + structured diagnostics
    config/                 cvar registry (cvar.hpp/cvar.cpp) and versioned INI save/load
    gui/                    ImGui OpenGL bootstrap, WndProc, background frame draw
    helpers/                hook manager, logging, strings, weapon helpers, StringFinder
    features/
      aimbot.cpp/.h         shared aimbot targets/helpers
      rage/                 rage aimbot, no-recoil, no-spread, anti-aim, fake-lag, autoroute
      legit/                legit aimbot, triggerbot, knifebot
      hns/                  bunnyhop, strafe, fast run, ground strafe, jump bug
      misc/                 anti-AFK, chat spammer, fake latency, ID hook, name stealer,
                            skip frames, snapshot, SteamID changer
      sound/                BASS sound init and sound ESP
      visuals/
        chams/              OpenGL studio chams + StudioModelRenderer gates
        esp/                player/world ESP, hitbox collection, radar, snaplines
        light/              studio dynamic lighting/lightmaps
        local/              local-player visuals, skins, removals, world effects
        menu/               in-game menu and its tabs
        toasts/             notifications
      lua/                  Lua 5.4 state setup, LuaBridge bindings, script loading
  loader/                   injector executable (DX11 ImGui)
examples/lua/               example scripts to copy into scripts/
tests/                      standalone x86 tests for scan helpers, Vector math and offset patterns
```

Third-party sources are vendored as submodules: `detours`, `imgui`, `lua`, `luabridge`.

## Load and abort flow

1. `sakura.exe` finds `hl.exe` and injects `sakura.dll` (remote `LoadLibrary` stub).
2. `DllMain` computes the cheat directory (next to the DLL) and `HLDir`, then starts the `Load()` worker thread.
3. `Load()`:
   - creates the runtime directories (`assets`, `assets/routes`, `configs`, `scripts`),
   - waits up to ~10 seconds for the game modules via `AutoOffset::GetRendererInfo()`,
   - resolves all required signatures/offsets, validating module ranges and the copied game tables,
   - swaps the client/engine/studio function tables and installs Detours hooks and byte patches,
   - loads the config (`LoadCvar()`), hooks user messages, installs OpenGL hooks, reloads Lua scripts and initializes sound,
   - polls `Sakura::Unloading` every 100 ms.
4. Any **critical** failure calls `AbortLoad()`: diagnostics are summarized to `sakura.log`, all Detours/byte patches are restored, swapped game function tables are restored, and the DLL unloads itself with `FreeLibraryAndExitThread` — the game process is not terminated.
5. Optional items (interpolation patches, sky texture, SteamID call patch) are logged as non-critical and skipped if unavailable.

### Module and offset resolution

`AutoOffset` finds addresses at runtime by pattern scanning the loaded game modules. All opcode/operand offsets are collected in `OffsetLayout` in `offsets/offset.cpp`; the engine/studio table resolvers try documented per-build candidate slots and validate the result against the module ranges before dereferencing it.

Failures are recorded with `AutoOffset::ReportFailure()` and include the offset name, reason, searched pattern/mask, and module path/base/size/PE timestamp/checksum. See [BUILDING.md](BUILDING.md) for the documented Steam CS 1.6 `1.1.2.7` profile.

## Hook inventory

### Swapped game function tables

Installed in `HookClientFunctions()`, `HookStudioFunctions()` and `HookStudiModelRendererFunctions()` after the originals are copied (`g_Client`, `g_Engine`, `g_Studio`, `g_Interface`, `g_StudioModelRenderer`).

| Table / target | Replacement | Purpose |
| --- | --- | --- |
| `cl_clientfunc_t::HUD_Frame` | `HUD_Frame` | Per-frame upkeep; clears ESP/hitbox collectors; calls skins/screenshot/sky/fade/map/fog |
| `cl_clientfunc_t::CL_CreateMove` | `CL_CreateMove` | Runs gameplay features and Lua `SAKURA_CLIENT_MOVE` |
| `cl_clientfunc_t::V_CalcRefdef` | `V_CalcRefdef` | Pre/post view setup: recoil, no-spread visual, radar, viewmodel FOV, thirdperson |
| `cl_clientfunc_t::HUD_Redraw` | `HUD_Redraw` | Heartbeat timestamp, overview/KZ overlays |
| `cl_clientfunc_t::HUD_Key_Event` | `HUD_Key_Event` | Menu toggle, Lua `SAKURA_CLIENT_BIND`, feature keybinds |
| `cl_clientfunc_t::HUD_AddEntity` | `HUD_AddEntity` | Deathmarks, local fake-lag history, backtracking, bullet traces, Lua `SAKURA_ADD_ENTITY` |
| `cl_clientfunc_t::HUD_TempEntUpdate` | `HUD_TempEntUpdate` | Dynamic light draw pass |
| `cl_clientfunc_t::HUD_PlayerMoveInit` | `HUD_PlayerMoveInit` | Initializes movement texture metadata |
| `cl_clientfunc_t::HUD_PostRunCmd` | `HUD_PostRunCmd` | Prediction item hooks |
| `cl_clientfunc_t::HUD_ProcessPlayerState` | `HUD_ProcessPlayerState` | Normalizes hull bounds on a local copy |
| `cl_clientfunc_t::HUD_GetHullBounds` | `HUD_GetHullBounds` | Hull bounds override |
| `cl_clientfunc_t::CL_IsThirdPerson` | `CL_IsThirdPerson` | Third-person/emulated camera support |
| `cl_clientfunc_t::HUD_CreateEntities` | `HUD_CreateEntities` | Pass-through hook point |
| `cl_enginefunc_t::pfnVGUI2DrawCharacterAdd` | `pfnDrawUnicodeCharacter` | HUD text suppression option |
| `cl_enginefunc_t::pfnSPR_Set` | `pfnSPRSet` | HUD sprite color customization |
| `engine_studio_api_t::StudioEntityLight` | `Sakura::Light::Studio` | Studio lighting/lightmap options |
| `engine_studio_api_t::StudioDrawPoints` | `StudioDrawPoints` | Removes/handles viewmodel hands |
| `engine_studio_api_t::StudioSetRemapColors` | `StudioSetRemapColors` | Runs `Hitboxes::Get()` while studio models render |
| `engine_studio_api_t::StudioCheckBBox` | `StudioCheckBBox` | Keeps models visible for larger FOVs |
| `StudioModelRenderer_t::StudioRenderModel` | `StudioRenderModel_Gate` | Routes to `Sakura::Chams::Studio()` for chams/glow passes |
| `StudioModelRenderer_t::StudioSetupBones` | `StudioSetupBones_Gate` | Gate for bone setup hooks |
| `StudioModelRenderer_t::StudioRenderFinal_Hardware` | `StudioRenderFinal_Hardware_Gate` | Gate for render-final hooks |

The studio gates are `__declspec(naked)` x86 asm stubs (32-bit only; keep their calling convention intact).

### Detours hooks (`Sakura::Hooks::Attach`)

| Target | Replacement | Purpose |
| --- | --- | --- |
| `opengl32.dll!wglSwapBuffers` | `Hooked_wglSwapBuffers` | Drives the ImGui overlay/menu frame and presents |
| `opengl32.dll!glBegin` | `Hooked_glBegin` | Tracks smoke quads for no-smoke vertex suppression |
| `opengl32.dll!glClear` | `Hooked_glClear` | Adjusts depth clear behavior |
| `opengl32.dll!glColor4f` | `Hooked_glColor4f` | Applies chams colors/overrides |
| `opengl32.dll!glVertex3fv` | `Hooked_glVertex3fv` | Suppresses smoke primitives when no-smoke is enabled |
| `client.dll!EV_HLDM_FireBullets` | `Hooked_EV_HLDM_FireBullets` | Captures actual bullet firing parameters for bullet trace |
| `hw.dll!SCR_UpdateScreen` | `SCR_UpdateScreen` | Screen/render hook point |
| `hw.dll!PreS_DynamicSound` | `Sakura::Esp::DynamicSound` | Sound ESP collection, Lua `SAKURA_DYNAMICSOUND_PLAY`, sound overrides |
| `hw.dll!CL_Move` | `CL_Move` | Restores real send-packet state around movement |
| `hw.dll!Netchan_TransmitBits` | `Netchan_TransmitBits` | Fake-latency / sequence tracking |
| `hw.dll!Snapshot` / `Screenshot` | `ScreenShot::Snapshot` / `Screenshot` | Anti-screenshot frame skipping |

### Byte patches (`Sakura::Hooks::Patch`)

- **User-message callbacks:** pointers in the engine user-message list for `ResetHUD`, `TeamInfo`, `DeathMsg`, `ScoreAttrib`, `ServerName`, `SetFOV`, `MOTD` and `Damage`. A missing signature is a critical diagnostic and aborts load.
- **SteamID changer:** relative call displacement at the `Steam_GSInitiateGameConnection` call site (optional; skipped if the signature is unavailable or renderer is undefined).
- **Interpolation patches:** updates the `cl_updaterate` / `ex_interp` patch sites (optional; each missing site is logged and skipped).
- **Bullet trace event trace pointer:** `BulletTrace::Hook()` temporarily patches `g_pEngine->pEventAPI->EV_PlayerTrace` to `Hooked_EV_PlayerTrace` so the hook around `EV_HLDM_FireBullets` captures the real per-pellet trace endpoints (including spread/penetration) and draws beams from the actual shot trajectory. Restored on unload.
- **Engine GL proc slots:** `OpenGL::Hook()` scans `hw.dll` for the SDL GL loader sequences of `glBegin`, `glClear`, `glColor4f` and `glVertex3fv` and patches both cached pointer slots for each to the matching hook, restoring the originals on unload. This is required on Steam builds where `hw.dll` resolves GL functions via `SDL_GL_GetProcAddress` and calls the stored driver pointers instead of the `opengl32.dll` exports.

`Hooks::RestoreAll()` detaches all Detours hooks and restores byte patches in reverse order. Table swaps are restored by `Unload()` or `RestoreGameTables()` on abort.

## Per-frame data flow

- **`HUD_Frame`** — clears the per-frame accumulators (`PlayerAim`, `PlayerBone`, `PlayerHitbox`, `PlayerEsp`, `WorldEsp`, `WorldEspPrev`, `WorldBone`, `WorldHitbox`, `PlayerHitboxNum`), runs skin/screenshot/sky/fade/map/fog updates, then calls the original client frame.
- **`CL_CreateMove`** — player/weapon state update, then when alive: aimbot logic, continue-fire, item post-frame, no-recoil, no-spread, route, anti-aim, fake-lag, name stealer, HNS movement features, fakelatency, weapon animation suppression; always KZ, anti-AFK, local bullet trace, chat spammer, then Lua `SAKURA_CLIENT_MOVE`.
- **`HUD_AddEntity`** — collects per-entity visual state (backtrack/deathmark/chams helpers, local fake-lag history) and dispatches Lua `SAKURA_ADD_ENTITY`.
- **Studio rendering** — `StudioSetRemapColors` -> `Sakura::Hitboxes::Get()` collects world/player hitbox geometry and ESP/aim targets (gated by enabled features). `StudioModelRenderer_t::StudioRenderModel` -> `Sakura::Chams::Studio()` draws chams/glow passes and then the original render.
- **Rendering / overlay** — `wglSwapBuffers` -> `HookImGui()` starts an ImGui frame, draws the fullscreen overlay (ESP/skeleton/sound/aim draws), dispatches Lua `SAKURA_WINDOW_RENDER`, draws the menu/popups, renders and calls `MenuHandle()`. The menu's Scripts tab dispatches Lua `SAKURA_MENU_RENDER`.
- **`HUD_Redraw`** — records `HudRedraw` timestamp and draws overview/KZ overlays.
- **`Unload()`** — restores swapped game tables and studio renderer pointer, calls `Hooks::RestoreAll()`, frees sound, closes Lua, shuts down ImGui/OpenGL backends, restores the game WndProc and unloads the DLL thread.

## Configuration

All settings are raw `float` fields in `CVARlist cvar` registered by `CVARlist::init()` in `config/cvar.cpp`. Config files live in `<sakura dir>\configs\<name>.ini`:

```ini
[SAKURA]
Version=1

[CVAR]
rage_active=1
rage_fov=45
...
```

`Sakura::Config::Load()`:

- reads the optional `[SAKURA] Version` (legacy files default to version 0),
- migrates known renamed keys (`legit_autoscope` -> `legit_fastzoom`),
- ignores and logs removed/unknown keys instead of applying them,
- keeps the registered default for missing keys and for malformed values,
- runs legacy colour migrations only for pre-version-1 configs,
- logs a summary line with loaded/defaulted/migrated/invalid/ignored counts.

The selected default config index is stored in `assets/config.sakura`. `default.ini` is the fallback virtual config name. Changing the schema requires bumping `kConfigVersion` in `config/cvar.cpp` and adding migration handling.

## Lua runtime

- Each `*.lua` under `scripts/` gets its own `lua_State` and `LuaScripts` entry (see `features/lua/luabind.cpp/.h`).
- Top-level chunk runs at load with the script's settings already loaded from `scripts/settings/<script filename>.ini`.
- Callbacks registered through `Hooks.Register(type, fn)` are dispatched from `Sakura::Lua::Dispatch()`; while a callback runs, `currentScriptIndex` points at that script so `Settings.*` read/write the correct per-script map.
- `Settings.Save*` immediately rewrites that script's settings file; `Settings.Load*` returns the supplied default for missing keys.
- A Lua exception in a callback is logged and clears that script's registered callbacks (the script remains loaded). Scripts can be reloaded from **Misc -> Config -> Reload Lua**.

## Threading model

Current code assumes a single game/main thread runs all hooks, feature logic, ImGui and rendering. The `Load()` worker thread only performs initialization, waits for the unload flag and then calls `Unload()`. `Sakura::Unloading` is read/written across threads as a plain `bool`. Avoid introducing asynchronous work (config writes, Lua reload, logging) without adding guards or moving it onto the game thread.

## Constraints and risk notes

- **32-bit only:** CS 1.6 and all offsets/structs are x86; naked studio gates use inline assembly.
- **OpenGL only:** `OpenGL::Hook()` fails cleanly on other renderers.
- **Binary layout coupling:** structures passed to the engine (`halflife/*`, `StudioModelRenderer_t`, `CBasePlayerWeapon` field offsets in `helpers/weapons.cpp`) must preserve layout.
- **No live test harness:** runtime behavior requires the game. Build verification is automated locally; keep load/unload symmetry and test in-game after hook/offset changes.
- **Event/UI scripts:** Lua render callbacks must only draw through the provided APIs and respect menu/window callback contexts.
