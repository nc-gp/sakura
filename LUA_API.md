# Lua API

Sakura runs Lua 5.4 scripts from the `scripts\` folder next to `sakura.dll` (recursively loaded `*.lua`). Every script gets its own `lua_State`, and each script's settings are persisted separately.

- Copy any file from [`examples/lua/`](examples/lua/) into `scripts\` to try it.
- Reload scripts from the **Reload Lua** button in the **Lua** tab (or restart the game).
- Script load and callback errors are written to `sakura.log`. A Lua error inside a registered callback clears that script's callbacks for the current session (the script stays loaded); fix the error and reload.
- Player indices are **1-based**, valid range **1..31**.

## Quick start

```lua
local IN_JUMP = 2

local function on_move(frametime, cmd, active)
    if LocalPlayer.IsAlive() and LocalPlayer.CheckButton(cmd, IN_JUMP) then
        -- ...
    end
end

Hooks.Register(SAKURA_CLIENT_MOVE, on_move)
```

## Callbacks

Register a function with `Hooks.Register(type, callback)`. Multiple callbacks per event type are allowed, but there is no unregister function — use a flag in your callback or reload scripts.

| Constant | Fired | Callback arguments |
| --- | --- | --- |
| `SAKURA_MENU_RENDER` | Each frame inside the selected script pane of the **Scripts** tab (only while the menu is open) | none |
| `SAKURA_WINDOW_RENDER` | Each ImGui overlay frame while visuals are active | none |
| `SAKURA_BACKGROUND_RENDER` | Each fullscreen overlay frame | none |
| `SAKURA_CLIENT_MOVE` | Each client CreateMove | `frametime`, `cmd` (`usercmd`), `active` |
| `SAKURA_CLIENT_BIND` | Each game key event | `down`, `keynum` |
| `SAKURA_DEATH_MESSAGE` | DeathMsg received | `killer`, `victim`, `headshot` |
| `SAKURA_NEWROUND_MESSAGE` | ResetHUD received | none |
| `SAKURA_SELFDAMAGE_MESSAGE` | Local player damage received | `damage` |
| `SAKURA_ADD_ENTITY` | When a visible entity is processed | `index`, `isPlayer`, `origin`, `angles` (guard against nil/zero when no entity) |
| `SAKURA_DYNAMICSOUND_PLAY` | Dynamic sound event | `entid`, `soundFile`, `volume`, `origin` |
| `SAKURA_SOUND_INIT` | BASS/sound system initialized | none |

Context notes:

- `SAKURA_MENU_RENDER` already runs inside the Scripts-tab child window. Draw inline widgets (e.g. `ImGui.Checkbox`) instead of opening a new window.
- `SAKURA_WINDOW_RENDER` is the place to call `ImGui.Window(...)` for a floating panel.
- `SAKURA_BACKGROUND_RENDER` is rendered inside the borderless background overlay; use it for `Render.*` drawing or HUD-like widgets.
- `SAKURA_CLIENT_BIND` does not consume the key; it only observes it. `down` is true on key press and false on release.

## Settings persistence

`Settings.*` store per-script values as floats in `scripts\settings\<script filename>.ini` (for example `scripts\settings\example.lua.ini`).

```lua
local enabled = Settings.LoadBool("enabled", true)
local distance = Settings.LoadInt("distance", 1500)
local scale = Settings.LoadFloat("scale", 1.0)

Settings.SaveBool("enabled", enabled)
Settings.SaveInt("distance", distance)
Settings.SaveFloat("scale", scale)
```

- Stored values are loaded before the script's top-level chunk runs.
- Every `Save*` rewrites the script's settings file immediately (all keys currently stored for that script). Save only when a widget value changes, not every frame.
- `LoadInt` converts the stored float to `int`; `LoadBool` treats any non-zero value as `true`.
- Keys are case-sensitive; missing keys return the supplied default value.

## Types

### `Vector(x, y, z)`
Properties `x`, `y`, `z`; methods `Length()`, `Length2D()`, `Normalize()`, `IsZero()`, `IsZero2D()`, `Make2D()`. Call methods with Lua colon syntax, for example `local len = v:Length()`.
Use `Game.WorldToScreen(v)` plus `Game.GameGetLastConvertedToScreenVector()` to project world positions.

### `Vector2D(x, y)`
Properties `x`, `y`; methods `Length()`, `Normalize()` (use colon syntax, e.g. `v2:Length()`); arithmetic operators `+`, `-`, `*`, `/`.

### `ImVec2(x, y)` / `ImVec4(x, y, z, w)`
Coordinates `x`, `y` (and `z`, `w` for `ImVec4`). Used by ImGui and `Render.*`.

### `ImColor(r, g, b, a)`
Four integer channels (0-255). Property `Value` exposes the normalized `ImVec4`.

### `usercmd` (Lua type bound from `usercmd_s`)
Properties: `lerp_msec`, `msec`, `viewangles` (`Vector`), `forwardmove`, `sidemove`, `upmove`, `lightlevel`, `buttons`, `impulse`, `weaponselect`, `impact_index`, `impact_position`.

### `player_weapon` (bound from `CBasePlayerWeapon`)
Properties: `fire_delay`, `weapon_state`, `flags`, `clip`, `id`, `in_reload`, `penetration`, `bullet_type`, `damage_1`, `damage_2`, `shots_fired`, `user3`, `prevtime`, `curtime`, `decrease_shots_fired`, `accuracy`, `spread`, `next_primary_attack`, `next_secondary_attack`, `next_attack`, `penetration_distance`, `wall_pierce_1`, `wall_pierce_2`.

### `screen_fade` (bound from `screenfade_t`)
Properties: `speed`, `_end`, `total_end`, `reset`, `r`, `g`, `b`, `a`, `flags`.

### `trace_result`
Returned by `Trace.Line(...)`. Read-only properties:
- `fraction` -> `number` - how far along the ray the trace travelled (`1.0` means nothing was hit).
- `endpos` -> `Vector` - final position of the trace.
- `normal` -> `Vector` - impact surface normal.
- `entity` -> `int` - entity index struck, or `0` when nothing/world was hit.
- `hitgroup` -> `int`
- `textureType` -> `int` - material code, compare with the `CHAR_TEX_*` constants.
- `startsolid`, `allsolid`, `inopen`, `inwater` -> `bool`

## Namespaces

### `Hooks`
- `Register(type, callback)` — attach a callback to one of the constants above.

### `Game`
- `WorldToScreen(Vector origin)` -> `bool` — projects `origin` and stores the 2D result. Fetch it with `Game.GameGetLastConvertedToScreenVector()` -> `Vector`.
- `GameGetLastConvertedToScreenVector()` -> `Vector` — screen-space result of the last successful projection.
- `SendPacket(bool status)` — toggles the engine send-packet pointer.
- `LoadSound(path)` -> sound handle — loads `<sakura dir>\<path>` through BASS. Returns `0`/logs on failure.
- `PlaySound(handle, volume)` — plays a previously loaded sound.
- `ChangeNextSoundVolume(volume)` — overrides dynamic sound volume.
- `GetTime()` -> `number` — `GetTickCount()` milliseconds.
- `GetClientTime()` -> `number` — engine client time.
- `CreateVisibleEntity(entityType, entityIndexToCopy, Vector origin, checkPlayerEntity = false)` -> `bool` — changes an entity's origin and creates a visible entity copy.
- `CreateBeamPoint(start, end, [color], [life], [width], [amplitude], [speed], [startFrame], [framerate])` — draws a `sprites/laserbeam.spr` beam. `color` is an `ImColor` (default white), `life` defaults to `0.1` and is clamped to at least `0.05`, `width` defaults to `1.0`, `amplitude` defaults to `0`, `speed` to `2`, `startFrame` to `0`, `framerate` to `0`.
- `GetCommandString(cvar)` -> `string` / `GetCommandFloat(cvar)` -> `number` / `GetCommandInt(cvar)` -> `int` — read a game console variable.
- `ExecuteCommand(command)` — queue a game console command.

### `Render`
Drawing calls operate on the current ImGui window's draw list — call them from render/background callbacks.
- `AddRect(start, end, color, rounding, flags, thickness)`
- `AddRectFilled(start, end, color, rounding, corners)`
- `AddLine(start, end, color, thickness)`
- `AddText(position, color, text)`

### `ImGui`
- `Window(title, flags, callback)` — opens an ImGui window and runs `callback` while it is open.
- `Text(text)`
- `Button(text)` -> `bool`
- `Checkbox(label, current)` -> `bool`
- `SameLine()`
- `Spacing()`
- `Combo(label, current, options)` -> `int` — `options` is a double-null-separated string, e.g. `"Off\0On\0"`.
- `Slider(label, value, min, max)` -> `int`
- `KeyBind(label, key)` -> `number` — keybind selector; pass a key constant such as `K_F8` or `-1`.
- `Color(label, ImColor)` -> `ImColor` — color picker with alpha bar.
- `GetWindowSize()` -> `ImVec2`
- `CalcTextSize(text)` -> `ImVec2`

### `LocalPlayer`
- `GetIndex()` -> 1-based local player index; `GetTeam()`; `GetFlags()`; `GetHealth()`; `GetButtons()`
- `CheckFlag(flag)`; `CheckButton(cmd, button)`; `PressButton(cmd, button)`; `ReleaseButton(cmd, button)`
- `GetOrigin()`; `GetEyePosition()`; `GetViewAngles()`; `SetViewAngles(Vector)`
- `GetVelocity()`; `GetBaseVelocity()` -> `Vector`
- `PredictOrigin(seconds)` -> `Vector` - linear origin extrapolation using velocity + basevelocity (no collision, friction or gravity; useful for short look-ahead only).
- `IsAlive()`; `IsSpectator()`; `IsScoped()`; `IsInGame()`; `IsFlashed()`; `GetFlashPercentage()`
- `GetScreenFade()` -> `screen_fade`
- `IsCurWeaponKnife()`; `IsCurWeaponPistol()`; `IsCurWeaponNade()`; `IsCurWeaponSniper()`; `IsCurWeaponRifle()`; `IsCurWeaponShotgun()`; `IsCurWeaponMachineGun()`; `IsCurWeaponSubMachineGun()`
- `GetWeapon()` -> `player_weapon`
- `FixMoveStart(cmd)`; `FixMoveEnd(cmd)`

### `Player` (index 1..31)
- `IsAlive(index)`; `IsSpectator(index)`; `GetTeam(index)`; `GetHealth(index)`; `GetPing(index)`
- `GetOrigin(index)` -> `Vector` (returns `Vector(9999, 0, 0)` for invalid/missing entities)
- `GetAngles(index)` -> `Vector` (current entity angles)
- `GetVelocity(index)`; `GetBaseVelocity(index)` -> `Vector`
- `GetMins(index)`; `GetMaxs(index)` -> `Vector` (hull bounds from entity state)
- `PredictOrigin(index, seconds)` -> `Vector` - linear origin extrapolation using velocity + basevelocity (returns `Vector(9999, 0, 0)` for invalid/missing entities).
- `GetName(index)` -> `string`; `GetModelName(index)` -> `string`
- `GetDistance(index)` -> `int` (distance / 22); `GetActualDistance(index)` -> `float` (world units)

### `Entity` (any entity index; bounds-checked)
- `IsValid(index)` -> `bool`; `IsPlayer(index)` -> `bool`; `IsSpectator(index)` -> `bool`
- `GetOrigin(index)`; `GetAngles(index)` -> `Vector`
- `GetVelocity(index)`; `GetBaseVelocity(index)` -> `Vector`
- `GetMins(index)`; `GetMaxs(index)` -> `Vector`
- `PredictOrigin(index, seconds)` -> `Vector` - linear origin extrapolation using velocity + basevelocity.
- `GetHealth(index)`; `GetTeam(index)`; `GetOwner(index)`; `GetSequence(index)` -> `int`
- `GetModelName(index)` -> `string` (returns `"Unknown"` when unavailable)

### `Trace`
- `Line(start, end, [ignoreEntity], [flags])` -> `trace_result` - engine player trace between two `Vector` positions. `ignoreEntity` defaults to `-1` (no entity ignored) and `flags` defaults to `PM_GLASS_IGNORE`. Uses the current player hull; returns a default hitless result when not in a map.
- `Visible(start, end, [ignoreEntity], [flags])` -> `bool` - true when the trace reaches the end without being blocked (`fraction >= 0.999` and not starting/ending in solid). To check whether a specific player is visible, use `Trace.Line(...).entity == index` (see `examples/lua/trace_esp.lua`).

### `Settings`
- `SaveInt(name, value)`; `SaveFloat(name, value)`; `SaveBool(name, value)`
- `LoadInt(name, default)`; `LoadFloat(name, default)`; `LoadBool(name, default)`

### `Log`
- `File(text)` — append to `sakura.log`.
- `Console(text)` — write to the game console/log destination.

### `Notify`
- `Create(title, seconds = 3)` — show a Sakura toast notification.

## Constants

Available globals include:

- Teams: `TEAM_TT`, `TEAM_CT`; entity types: `ENTITY_TYPE_NORMAL`, `ENTITY_TYPE_PLAYER`.
- Trace flags: `PM_NORMAL`, `PM_STUDIO_IGNORE`, `PM_STUDIO_BOX`, `PM_GLASS_IGNORE`, `PM_WORLD_ONLY`.
- Texture material codes: `CHAR_TEX_CONCRETE`, `CHAR_TEX_METAL`, `CHAR_TEX_DIRT`, `CHAR_TEX_VENT`, `CHAR_TEX_GRATE`, `CHAR_TEX_TILE`, `CHAR_TEX_SLOSH`, `CHAR_TEX_WOOD`, `CHAR_TEX_COMPUTER`, `CHAR_TEX_GLASS`, `CHAR_TEX_FLESH`.
- Entity flags: `FL_FLY`, `FL_SWIM`, `FL_CONVEYOR`, `FL_CLIENT`, `FL_INWATER`, `FL_MONSTER`, `FL_GODMODE`, `FL_NOTARGET`, `FL_SKIPLOCALHOST`, `FL_ONGROUND`, `FL_PARTIALGROUND`, `FL_WATERJUMP`, `FL_FROZEN`, `FL_FAKECLIENT`, `FL_DUCKING`, `FL_FLOAT`, `FL_GRAPHED`, `FL_IMMUNE_WATER`, `FL_IMMUNE_SLIME`, `FL_IMMUNE_LAVA`, `FL_PROXY`, `FL_ALWAYSTHINK`, `FL_BASEVELOCITY`, `FL_MONSTERCLIP`, `FL_ONTRAIN`, `FL_WORLDBRUSH`, `FL_SPECTATOR`, `FL_CUSTOMENTITY`, `FL_KILLME`, `FL_DORMANT`.
- Buttons: `IN_ATTACK`, `IN_JUMP`, `IN_DUCK`, `IN_FORWARD`, `IN_BACK`, `IN_USE`, `IN_CANCEL`, `IN_LEFT`, `IN_RIGHT`, `IN_MOVELEFT`, `IN_MOVERIGHT`, `IN_ATTACK2`, `IN_RUN`, `IN_RELOAD`, `IN_ALT1`, `IN_SCORE`.
- Keys: `K_TAB`, `K_ENTER`, `K_ESCAPE`, `K_SPACE`, `K_0`..`K_9`, `K_A`..`K_Z`, `K_BACKSPACE`, `K_UPARROW`, `K_DOWNARROW`, `K_LEFTARROW`, `K_RIGHTARROW`, `K_ALT`, `K_CTRL`, `K_SHIFT`, `K_F1`..`K_F12`, `K_INS`, `K_DEL`, `K_PGDN`, `K_PGUP`, `K_HOME`, `K_END`, keypad and mouse keys (`K_MOUSE1`..`K_MOUSE5`), `K_MWHEELDOWN`, `K_MWHEELUP`, `K_CAPSLOCK`, `K_PAUSE`.
- Weapons: `WEAPON_NONE`, `WEAPON_P228`, `WEAPON_GLOCK`, `WEAPON_SCOUT`, `WEAPON_HEGRENADE`, `WEAPON_XM1014`, `WEAPON_C4`, `WEAPON_MAC10`, `WEAPON_AUG`, `WEAPON_SMOKEGRENADE`, `WEAPON_ELITE`, `WEAPON_FIVESEVEN`, `WEAPON_UMP45`, `WEAPON_SG550`, `WEAPON_GALIL`, `WEAPON_FAMAS`, `WEAPON_USP`, `WEAPON_GLOCK18`, `WEAPON_AWP`, `WEAPON_MP5N`, `WEAPON_M249`, `WEAPON_M3`, `WEAPON_M4A1`, `WEAPON_TMP`, `WEAPON_G3SG1`, `WEAPON_FLASHBANG`, `WEAPON_DEAGLE`, `WEAPON_SG552`, `WEAPON_AK47`, `WEAPON_KNIFE`, `WEAPON_P90`, `WEAPON_SHIELDGUN`.
- ImGui window flags: `ImGuiWindowFlags_None`, `ImGuiWindowFlags_NoTitleBar`, `ImGuiWindowFlags_NoResize`, `ImGuiWindowFlags_NoMove`, `ImGuiWindowFlags_NoScrollbar`, `ImGuiWindowFlags_NoScrollWithMouse`, `ImGuiWindowFlags_NoCollapse`, `ImGuiWindowFlags_AlwaysAutoResize`, `ImGuiWindowFlags_NoBackground`, `ImGuiWindowFlags_NoSavedSettings`, `ImGuiWindowFlags_NoMouseInputs`, `ImGuiWindowFlags_MenuBar`, `ImGuiWindowFlags_HorizontalScrollbar`, `ImGuiWindowFlags_NoFocusOnAppearing`, `ImGuiWindowFlags_NoBringToFrontOnFocus`, `ImGuiWindowFlags_AlwaysVerticalScrollbar`, `ImGuiWindowFlags_AlwaysHorizontalScrollbar`, `ImGuiWindowFlags_AlwaysUseWindowPadding`, `ImGuiWindowFlags_NoNavInputs`, `ImGuiWindowFlags_NoNavFocus`, `ImGuiWindowFlags_UnsavedDocument`, `ImGuiWindowFlags_NoNav`, `ImGuiWindowFlags_NoDecoration`, `ImGuiWindowFlags_NoInputs`.

## Examples

- [`examples/lua/example.lua`](examples/lua/example.lua) — settings pane, persisted W2S player box ESP, bunnyhop and message callbacks.
- [`examples/lua/menu_window.lua`](examples/lua/menu_window.lua) — floating window with persisted checkbox/slider/keybind/button.
- [`examples/lua/keybind_handler.lua`](examples/lua/keybind_handler.lua) — reacting to key presses via `SAKURA_CLIENT_BIND`.
- [`examples/lua/chat_spammer.lua`](examples/lua/chat_spammer.lua) — persisted interval/message chat spammer.
- [`examples/lua/name_stealer.lua`](examples/lua/name_stealer.lua) — random player-name stealer with spectator filtering.
- [`examples/lua/kill_sound.lua`](examples/lua/kill_sound.lua) — kill-confirmation sound loaded on `SAKURA_SOUND_INIT` and played on `SAKURA_DEATH_MESSAGE`.
- [`examples/lua/trace_esp.lua`](examples/lua/trace_esp.lua) - prediction/trace overlay using `Trace.Line`, `Player.PredictOrigin` and `LocalPlayer.GetVelocity`.

## Known limitations

- There is no unregister/remove-callback API.
- A Lua exception in a callback removes all callbacks for that script until reload.
- `Game.ExecuteCommand` / command getters use a fixed 256-byte internal buffer; keep commands short.
- `Game.WorldToScreen` stores only the most recent projection; copy the returned `Vector` before projecting another point.
- `Entity.*` and `Trace.*` are intended for in-game callbacks; values are zero/default when no map is active or an index is invalid.
