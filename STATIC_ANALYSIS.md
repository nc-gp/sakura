# Static Analysis

Static-analysis status for Sakura (started alongside v1.104). The goal is to keep warnings visible and track findings without turning every normal build into a code-analysis run.

## Running the checks

Normal builds use MSVC warning level 4 (`/W4`) in both `sakura.vcxproj` and `loader\loader.vcxproj`.

Code analysis is run explicitly:

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" `
    sakura.sln /t:Rebuild /p:Configuration=Release /p:Platform=x86 `
    /p:RunCodeAnalysis=true /m /nologo /v:minimal
```

The analysis output includes third-party code compiled into the projects (ImGui, Detours, Lua, LuaBridge, BASS, SOIL/stb). Vendored `.cpp` sources are isolated per-file in the project files (`TurnOffAllWarnings` plus analyzer-only `DisableSpecificWarnings`), and third-party headers included from `client.h` are wrapped in scoped `#pragma warning(push/pop)` blocks. Treat new findings in those files separately from first-party `sakura/source` and `sakura/loader` code.

## Results (2026-12-27)

After the baseline and two cleanup passes:

| Scope | Code analysis | /W4 compiler |
| --- | ---: | ---: |
| First-party Sakura source | 0 | 0 |
| First-party loader | 0 | 0 |
| Tests | 0 | 0 |
| Vendored / submodule sources | 0 (isolated) | 0 (isolated) |

`/W4` and `/analyze` both report zero first-party warnings in the configured build, with no project-wide warning suppressions remaining outside the scoped vendor-header and inline-asm exceptions documented below.

### Baseline (before cleanup)

Initial MSVC code analysis reported **260 warnings** (first-party Sakura 75, loader 7, tests 2, vendored 176). With `/W4` enabled, the first cleanup pass left **234 code-analysis** and **261 `/W4`** warnings, dominated by `C26495` uninitialized members and unused-parameter/stub warnings.

## Fixed

### Safety and correctness
- `autoroute.cpp`: route index/bounds validation and null-terminated map-name handling.
- `soundesp.cpp`, `radar.cpp`: missing `pmove` null checks.
- `trace.cpp`: handled `GetLeafFromPoint` returning null.
- `hitboxes.cpp`: initialized `m_pRenderModel`.
- `skins.cpp`: bounded/null-terminated cached server name.
- `loader\injector.cpp`: typed API pointer initialization, removed double `CloseHandle` on snapshots, null checks for kernel32/proc lookups; targeted `#pragma warning(suppress: 28159)` documents the intentional legacy `GetVersionEx` Win9x/Me/XP probe.
- `loader\main.cpp`: validated render-target creation and back-buffer pointer; switched process polling to `GetTickCount64`.
- `esp.cpp`: fixed `DrawReload` call argument order (index/sequence/x/y) while resolving its type-mismatch warnings.
- `Vector2D`, small value structs: initialized members where safe.

### C26495 uninitialized members
- Added safe default member initializers/zero-init to `offsets/offset.h`, `player.h`, `features/rage/autoroute.h`, `features/visuals/esp/esp.h`, `features/aimbot.h`, and `features/visuals/esp/hitboxes.h` without changing struct layout or game ABI fields.
- Wrapped third-party headers included from `client.h` (BASS, ImGui/SOIL/OpenGL, Half-Life SDK, Lua/LuaBridge) in scoped warning blocks so vendor `C26495` findings do not return.

### /W4 cleanup
- `studiomodelrender.cpp`: kept required engine signatures on naked forwarding stubs; locally suppressed `C4409/C4410` around the inline-asm `g_StudioModelRenderer.StudioGetAnim` jump.
- `menu_widgets.cpp`, `weapons.cpp`, `client.cpp`, `main.cpp`, `strafe.cpp`, loader entry points: removed unused parameters/locals and dead wrappers.
- Shadowing (`C4459/C4458/C4456`) fixed in `cvar.cpp`, `stringfinder.cpp`, `antiaim.cpp`, and menu search code; non-const reference conversions fixed with by-value helpers where appropriate (`laim.cpp`, `Vector.h/.cpp`, `menu_widgets.cpp`).
- Signed/unsigned comparisons fixed in `autoroute.cpp`, `antiaim.cpp`, `namestealer.cpp`, ESP/hitbox/menu loops and tick timers.
- `menu.cpp`: added explicit fallback return in `CheckWeapon`, fixed UTF-8 degree-sign warning (`C5321`), removed unused sub-page helpers; `cvar.cpp`: fixed format-string/path conversions.
- `client.h`: removed all project-wide blanket suppressions (`4005`, `4018`, `4244`, `4715`, `4819`, `4996`, `4700`, `4305`, `4410`, `4409`, `4002`) after fixing their underlying findings.
- Legacy `C4244` cleanup: made all 352 implicit numeric conversions explicit across 33 files with `static_cast` / typed float literals (weapon spread math, penetration/damage arithmetic, radar/ImGui coordinates, hitbox index lookups, angle math, and color byte conversions).

### Vendored code
- Marked vendored `ClCompile` items in `sakura.vcxproj` and `loader\loader.vcxproj` as `TurnOffAllWarnings` and disabled the analyzer rules those third-party sources trigger, so normal/analyze builds report first-party issues only.

## Remaining follow-up debt

- [ ] **New vendor files.** When adding third-party sources/headers, isolate them the same way (per-file project metadata and scoped warning blocks around includes) so first-party warning cleanliness is preserved.
- No known first-party `/W4` or `/analyze` warning debt remains; keep new first-party code clean without reintroducing project-wide suppressions.
