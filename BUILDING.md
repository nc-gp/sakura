# Building Sakura

## Requirements

- Windows 10/11 (x86 build target)
- **Visual Studio 2022** with the **Desktop development with C++** workload and the **x86** MSVC toolchain (`v143` toolset)
- Git, with submodules initialized
- A 32-bit Windows SDK (installed with the VS workload) — `d3d11.lib`, `opengl32.lib`, `winmm.lib`, `shlwapi.lib` all come from it
- The legacy DirectX SDK (June 2010) is **no longer required**; the loader links `d3d11.lib` from the Windows SDK

## Get the sources

```powershell
git clone --recurse-submodules https://github.com/nc-gp/sakura.git
# or, in an existing clone:
git submodule update --init --recursive
```

## Build

From the repository root (Developer PowerShell or any shell that can reach MSBuild):

```powershell
# whole solution, Release, 32-bit
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" `
    sakura.sln /p:Configuration=Release /p:Platform=x86 /m

# only one project (the .vcxproj files are standalone-buildable too)
MSBuild sakura\sakura.vcxproj /p:Configuration=Release /p:Platform=Win32 /m
MSBuild sakura\loader\loader.vcxproj /p:Configuration=Release /p:Platform=Win32 /m
```

Or open `sakura.sln` in Visual Studio 2022, choose **Release | x86** (the platform is Win32 underneath) and build the solution.

Both projects are 32-bit only because Counter-Strike 1.6 is a 32-bit process. The solution's `x64` entries map to the same Win32 configuration; use `x86` / `Win32`.

## Output layout

Both projects write into **`sakura\sakura\`** (gitignored):

```
sakura\sakura\
  sakura.exe    <- loader / injector (requires admin, injects into hl.exe)
  sakura.dll    <- cheat DLL (loaded by sakura.exe)
  assets\       <- created on first run; config.sakura, routes, optional skin textures
  configs\      <- created on first run; saved INI configs
  scripts\      <- created on first run; Lua scripts
  sakura.log    <- created on first run
```

## Running / manual smoke test

1. Start Counter-Strike 1.6 (`hl.exe`) and make sure the video renderer is **OpenGL** (Sakura refuses other renderers).
2. Start `sakura\sakura\sakura.exe` (accept the UAC prompt) while the game is running.
3. Click **Inject** (or enable auto-inject). The "Sakura loaded!" popup should appear; the menu opens with `gui_key` (default `Insert`).
4. Check `sakura.log` next to the DLL for startup output or offset/pattern errors.
5. Use the menu's Unload button to verify a clean unload back to vanilla CS.

Optional assets (for example skin textures under `assets\skins\...`) are not shipped in this repository; missing files are logged and the affected feature falls back to default textures.

## Supported game builds / constraints

- **Game:** Counter-Strike 1.6, 32-bit `hl.exe` (GoldSrc). Steam and legacy/non-Steam builds are both targeted by the offset scanner; it looks for `hw.dll`, `client.dll`, `GameUI.dll`, `vgui.dll`, `vgui2.dll` and has fallback byte patterns for old-patch / new-patch / Steam layouts.
- **Renderer:** OpenGL only. The cheat refuses to load with any other renderer ("Please run game in OpenGL renderer mode").
- **Process:** 32-bit only. There is no x64 build (the solution only has x86/Win32 configurations).
- **Documented offset profile:** Steam CS 1.6 `PatchVersion=1.1.2.7` (from `cstrike/steam.inf`): `hw.dll` PE timestamp `0x5F3D8DCC`, checksum `0x00191EDD`; `client.dll` timestamp `0x5F28CDE0`, checksum `0x00117869`; `hl.exe` timestamp `0x5F28CD59`, checksum `0x0001C2CB`. On this build the resolver selects `Initialize+0x1D` and `HUD_GetStudioModelInterface+0x1A` (logged at load). Record new build fingerprints here after verifying them in-game.

## Notes

- `sakura/libs/lua54.lib` is a prebuilt library; Lua source from the `lua` submodule is also compiled into the DLL.
- Offsets are found at runtime by byte-pattern scanning of the loaded CS 1.6 modules; there is no separate game-version build step.
- Lua 5.4 + LuaBridge are used for scripting; see `TODO.md` for docs status.
