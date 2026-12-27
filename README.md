<h1 align="center">
  <br>
  <a href="https://github.com/nc-gp/sakura"><img src="https://i.imgur.com/WFsf63R.png" alt="Sakura" width="200"></a>
  <br>
  Sakura
  <br>
</h1>

<div align="center">
  <img src="https://img.shields.io/badge/License-MIT-green">
  <img src="https://img.shields.io/badge/Language-C%2B%2B-red">
  <img src="https://img.shields.io/badge/Platform-Windows%20x86-blue">
</div>

<h4 align="center">Sakura is a free and public cheat for Counter-Strike 1.6 written in <b>C++</b>.</h4>

## Preview

<p align="center">
  <img src="docs/images/loader.png" alt="Sakura loader" width="260">
</p>

<p align="center">
  <img src="docs/images/menu-rage.jpg" alt="Sakura Rage Aimbot menu" width="49%">
  <img src="docs/images/menu-visuals.jpg" alt="Sakura Player ESP menu" width="49%">
</p>

## Documentation

| Document | Audience | Contents |
| --- | --- | --- |
| [BUILDING.md](BUILDING.md) | Developers / testers | Prerequisites, MSBuild commands, output layout, smoke test, supported game build |
| [ARCHITECTURE.md](ARCHITECTURE.md) | Developers | Module map, load/abort flow, hook inventory, frame flow, config format, Lua runtime, threading |
| [LUA_API.md](LUA_API.md) | Script authors | Callbacks, namespaces, types, constants, persistence and limitations |
| [examples/lua/](examples/lua/) | Script authors | Copy-ready example scripts |
| [CHANGELOG.md](CHANGELOG.md) | Everyone | Notable changes and rework milestones |
| [TODO.md](TODO.md) | Contributors | Current backlog and risk notes |
| [STATIC_ANALYSIS.md](STATIC_ANALYSIS.md) | Developers | MSVC `/W4` and code-analysis baseline, findings and follow-up issues |

## Features

- **Modern ImGui menu** with searchable, grouped settings and customizable colors.
- **Versioned configuration system** — INI configs with version header, defaults for new keys, renamed-key migration and diagnostics for removed/invalid values.
- **Lua 5.4 scripting** — per-script state, persisted `Settings.*`, ImGui/Render bindings, entity/game helpers and lifecycle callbacks.
- **Rage and legit combat** — aimbots, triggerbot, knifebot, anti-aim, no-recoil, no-spread, fake-lag, autoreset routes.
- **Movement/HNS** — bunnyhop, strafe, fast run, ground strafe, jump bug and KZ helpers.
- **Visuals** — player/world ESP, skeleton and hitbox ESP, chams/glow, sound ESP, radar, snaplines, skin/model replacements, sky/fog/lightmap options, anti-screenshot.
- **Diagnostics** — structured offset/signature failures and graceful load refusal instead of terminating the game process.

## Player guide

### Requirements

- Windows 10/11.
- 32-bit Counter-Strike 1.6 (`hl.exe`, Steam or legacy install).
- The game video renderer **must be OpenGL**. Sakura refuses to load on other renderers and logs `Please run game in OpenGL renderer mode`.

### Usage

1. Build or obtain the output in `sakura\sakura\` (see [BUILDING.md](BUILDING.md) if building from source).
2. Start Counter-Strike 1.6 and confirm OpenGL is selected in the video options.
3. Run `sakura.exe` (accept the UAC prompt when asked) while the game is running.
4. Inject with the loader window. A success popup appears and the in-game menu opens with `Insert` by default.
5. Use the red **Unload** button in the menu footer to unload cleanly back to the game.

### Runtime folder layout

Everything is created next to `sakura.dll` / `sakura.exe`:

```
sakura\sakura\
  sakura.exe              loader / injector
  sakura.dll              cheat DLL
  sakura.log              diagnostics log (offsets, config load summary, Lua errors)
  assets\
    config.sakura         selected default config index
    routes\               saved route files (optional)
    skins\                optional skin textures (not shipped)
  configs\
    default.ini           virtual fallback config (always selectable)
    <name>.ini            saved user configs (versioned INI)
  scripts\
    <script>.lua          Lua scripts (copied from examples\lua\ to try)
    settings\
      <script>.lua.ini    per-script persisted Settings.* values
```

### Configs

Configs are saved to `configs\<name>.ini`:

```ini
[SAKURA]
Version=1

[CVAR]
rage_active=1
rage_fov=45
```

- Older unversioned configs and renamed keys are migrated automatically.
- Missing keys keep their registered defaults; unknown/removed keys and malformed values are logged in `sakura.log` under `[config]`.
- Use **Sakura -> Config** to create, select, reload, save or set the default config.
- **Auto config save** saves the current config when the menu closes.

### Lua scripts

1. Copy a script from `examples\lua\` into `scripts\` (for example `example.lua`).
2. Open the menu and click **Reload Lua** in the **Lua** tab, or restart the game.
3. Scripts with a menu pane appear under the **Scripts** tab; their values persist in `scripts\settings\`.

See [LUA_API.md](LUA_API.md) for the full API and [examples/lua/](examples/lua/) for sample scripts.

### Troubleshooting

- **Load refused / injected but menu does not open:** open `sakura.log`. Offset failures are logged as structured lines, e.g. `[offset] FAIL <name>: <detail> | module=... base=... size=... timestamp=... checksum=...`, followed by an environment summary. Share these lines when reporting issues.
- **Wrong renderer:** switch CS 1.6 to OpenGL; D3D/software renderers are unsupported.
- **Config values reset or missing:** check the `[config] loaded '...' (version ...): ...` summary in `sakura.log`. Keys not present in old configs fall back to defaults.
- **Lua errors:** script load/callback errors are written to `sakura.log`; fix the script and use **Reload Lua**.

### Known bugs

No open known bugs are tracked in the repository right now. See [TODO.md](TODO.md) for the backlog and risk notes.

## Developer guide

- Build instructions, unit tests, output layout and the tested CS 1.6 offset profile: [BUILDING.md](BUILDING.md).
- Codebase structure, startup/abort flow, hook inventory and frame flow: [ARCHITECTURE.md](ARCHITECTURE.md).
- Lua API and example scripts: [LUA_API.md](LUA_API.md) and [examples/lua/](examples/lua/).

```powershell
git clone --recurse-submodules https://github.com/nc-gp/sakura.git
```

Requirements: Visual Studio 2022 with the **Desktop development with C++** workload and the x86 MSVC toolset. The legacy DirectX SDK is not required. Both projects target 32-bit Windows only.

## Support

- Issues and bug reports: [github.com/nc-gp/sakura/issues](https://github.com/nc-gp/sakura/issues)
- Pull requests are welcome; keep changes focused and verify Release | x86 builds.

## Credits

- [BloodSharp](https://github.com/BloodSharp)
- [Dear ImGui](https://github.com/ocornut/imgui)
- [Lua](https://www.lua.org/)
- [LuaBridge](https://github.com/vinniefalco/LuaBridge)
- [Microsoft Detours](https://github.com/microsoft/Detours)

## License

Sakura is licensed under the MIT License. See [LICENSE](LICENSE) for details.
