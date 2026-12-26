# Static Analysis

Static-analysis baseline for Sakura (started alongside v1.104). The goal is to keep warnings visible and track findings without turning every normal build into a code-analysis run.

## Running the checks

Normal builds use MSVC warning level 4 (`/W4`) in both `sakura.vcxproj` and `loader\loader.vcxproj`.

Code analysis is run explicitly:

```powershell
& "C:\Program Files\Microsoft Visual Studio\2022\Community\MSBuild\Current\Bin\MSBuild.exe" `
    sakura.sln /t:Rebuild /p:Configuration=Release /p:Platform=x86 `
    /p:RunCodeAnalysis=true /m /nologo /v:minimal
```

The analysis output includes third-party code compiled into the projects (ImGui, Detours, Lua, LuaBridge, BASS, SOIL/stb). Treat those separately from first-party `sakura/source` and `sakura/loader` findings.

## Baseline results (2026-12-27)

Initial MSVC code analysis (`RunCodeAnalysis=true`, before fixes) reported **260 warnings**:

| Scope | Warnings |
| --- | ---: |
| First-party Sakura source | 75 |
| First-party loader | 7 |
| Tests | 2 |
| Vendored / submodule sources | 176 |

Initial first-party code-analysis breakdown:

| Rule | Count | Meaning |
| --- | ---: | --- |
| C26495 | 66 | uninitialized struct/class members |
| C6385 | 3 | invalid array read / unchecked index |
| C6011 | 3 | possible null pointer dereference |
| C6054 | 2 | string may not be null-terminated |
| C6001 | 1 | use of uninitialized memory |

### Current after the first cleanup pass

With `/W4` enabled, the combined rebuild reports **234 code-analysis warnings** and **261 normal `/W4` warnings**:

| Scope | Code analysis | /W4 compiler |
| --- | ---: | ---: |
| First-party Sakura source | 55 | 98 |
| First-party loader | 1 | 6 |
| Tests | 0 | 0 |
| Vendored / submodule sources | 178 | 157 |

All remaining first-party code-analysis warnings are `C26495` except one loader `C28159` (`GetVersionEx`). The remaining `/W4` findings are mostly C4100 unused parameters (60), C4389 signed/unsigned comparisons (12), C4459/C4458/C4456 shadowing (15), C4239 reference conversions (5), and C4189/C4505 unused locals/functions (7).

## Fixed in the baseline pass

- `autoroute.cpp`: added route index/bounds validation and safe null-terminated map-name handling.
- `soundesp.cpp`, `radar.cpp`: added missing `pmove` null checks.
- `trace.cpp`: handled `GetLeafFromPoint` returning null.
- `hitboxes.cpp`: initialized `m_pRenderModel`.
- `skins.cpp`: bounded/null-terminated cached server name.
- `loader\injector.cpp`: typed API pointer initialization, removed double `CloseHandle` on snapshots, null checks for kernel32/proc lookups.
- `loader\main.cpp`: validated render-target creation and back-buffer pointer.
- `loader\menu.cpp`: switched process polling to `GetTickCount64`.
- `Vector2D`, small value structs: initialized members where safe.

## Remaining findings / follow-up issues

### First-party code analysis
- [ ] **C26495 — uninitialized struct members (55 warnings).** Remaining files: `offsets/offset.h` (17), `player.h` (15), `features/rage/autoroute.h` (8), `features/visuals/esp/esp.h` (6), `features/aimbot.h` (5), `features/visuals/esp/hitboxes.h` (4). Zero-initialize or add default member initializers case by case, avoiding layout changes to structs that mirror game ABI data.
- [ ] **Loader C28159 — `GetVersionEx`.** Legacy Win98/Me behavior probe in `injector.cpp`; replace with `VerifyVersionInfo`/version helpers or explicitly document/suppress.

### /W4 warning cleanup
- [ ] C4100 unused parameters (mostly engine gate stubs and crank-style callbacks in `studiomodelrender.cpp`, `menu_widgets.cpp`, loader entry point).
- [ ] C4389 signed/unsigned comparisons in `autoroute.cpp`, `antiaim.cpp`, `namestealer.cpp`, menu tabs.
- [ ] C4459/C4458/C4456 shadowed variable names in `cvar.cpp`, `antiaim.cpp`, `stringfinder.cpp`, menu code.
- [ ] C4239 non-const reference conversions in `laim.cpp`, `nospread.cpp`, `raim.cpp`, `hitboxes.cpp`.
- [ ] C4189/C4505 unused local variables/functions in menu widgets and `hands.cpp`.

### Vendored code
- [ ] Decide whether to keep compiling vendored sources at `/W4` or mark them as external/low-warning files in the project files. Current vendor warnings are dominated by ImGui/stb/soil/C4244 and C4701.

### Blanket warning suppressions
- [ ] Gradually remove `#pragma warning(disable:...)` entries at the top of `sakura/source/client.h` after fixing or isolating the corresponding warnings. Keep suppressions scoped to specific third-party headers rather than global.
