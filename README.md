# PROBHAT FERI WINDOWS

Native Windows Input Method Editor (IME) written in **C++20** with **CMake**, **MSVC**, and Microsoft **Text Services Framework (TSF)** for Windows 10 and Windows 11 (x64).

## Three Independent Input Engines

| Engine | Display Name | Default Shortcut | Notes |
| --- | --- | --- | --- |
| **PROBHAT FERI** | প্রভাতফেরী | `Ctrl + Alt + P` | Bengali Unicode engine ported from Android source (4 keys flagged unverified) |
| **BIJOY 52** | বিজয় ৫২ | `Ctrl + Alt + B` | Independent Bijoy 52 engine (Unicode verified; `ClassicAnsi` awaits verified SutonnyMJ byte table) |
| **ENGLISH** | English | `Ctrl + Alt + E` | Standard US-QWERTY with native Windows pass-through mode |

## Project Status

**Phases 01–11 verified on Windows GitHub Actions** (VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0).  
**Phase 12 — Installer & Final Release** scripts, Inno Setup 6 (`PROBHAT-FERI-Setup.exe`), WiX v4 (`PROBHAT-FERI.msi`), CMake install rules, and CI packaging are implemented.

See documentation in `docs/`:
- `docs/MASTER_PROMPT.md`
- `docs/PROJECT_STATUS.md`
- `docs/TECHNICAL_ARCHITECTURE.md`
- `docs/PROJECT_STRUCTURE.md`
- `docs/TESTING_CHECKLIST.md`
- `Installer/FontLicense/FONT_LICENSES.md`

## Building on Windows (MSVC + CMake)

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=cl -DCMAKE_CXX_STANDARD=20 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
cmake --install build --prefix build\stage
```

To build the primary Windows installer (`PROBHAT-FERI-Setup.exe`) with Inno Setup 6:

```powershell
ISCC.exe /DStageDir=build\stage /DOutputDirPath=build /DAppVersion=0.1.0 Installer\Setup\ProbhatFeri.iss
```

To build the follow-up MSI package (`PROBHAT-FERI.msi`) with WiX Toolset v4:

```powershell
wix build Installer\Setup\ProbhatFeri.wxs -arch x64 -d StageDir=build\stage -o build\PROBHAT-FERI.msi
```

Automated Windows builds and packaging run in `.github/workflows/windows-build.yml`.

## Target Deliverables

- Primary Installer: **`PROBHAT-FERI-Setup.exe`**
- Optional Portable Package: **`PROBHAT-FERI-Portable.zip`**
- Follow-up Installer Package: **`PROBHAT-FERI.msi`** (WiX v4 definition ready)
- Debug symbols (`*.pdb`) are kept strictly for developer debugging and are excluded from user installers.

## Honest Remaining Notes

- No `.ttf`/`.otf`/`.ttc` font binaries are bundled yet. `SutonnyMJ` is proprietary (**must not be bundled without written permission**), and `Nikosh` redistribution terms must be verified before bundling.
- Windows 10/11 manual compatibility QA (`docs/TESTING_CHECKLIST.md`) across Notepad, Word, browsers, and AltGr layouts should be run on physical/VM Windows desktops prior to public release.

## Preserved Assets

The original Android IME source code (`app/`, `build.gradle.kts`, `settings.gradle.kts`, `gradle/`, `gradlew`) and the web companion viewer (`src/`, `index.html`, `package.json`, `vite.config.ts`) remain intact. The Android APK workflow is preserved as `.github/workflows/android-debug-apk.yml.disabled`. Windows Authenticode signing in `.github/workflows/windows-build.yml` uses the `WINDOWS_PFX_BASE64` and `WINDOWS_PFX_PASSWORD` repository secrets.
