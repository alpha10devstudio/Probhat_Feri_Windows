# PROBHAT FERI WINDOWS

Native Windows Input Method Editor (IME) written in **C++20** with **CMake**, **MSVC**, and Microsoft **Text Services Framework (TSF)** for Windows 10 and Windows 11.

## Three Independent Input Engines

| Engine | Display Name | Default Shortcut |
| --- | --- | --- |
| **PROBHAT FERI** | প্রভাতফেরী | `Ctrl + Alt + P` |
| **BIJOY 52** | বিজয় ৫২ | `Ctrl + Alt + B` |
| **ENGLISH** | English | `Ctrl + Alt + E` |

## Current Phase

**Phase 01 — Project Foundation** (CMake configuration, approved directory structure, JSON config defaults, shared C++20 interfaces, and interface contract test).

See documentation in `docs/`:
- `docs/MASTER_PROMPT.md`
- `docs/PROJECT_STATUS.md`
- `docs/TECHNICAL_ARCHITECTURE.md`
- `docs/PROJECT_STRUCTURE.md`

## Building on Windows (MSVC + CMake)

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_CXX_STANDARD=20
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

Automated Windows builds are configured in `.github/workflows/windows-build.yml`.

## Target Deliverables

- Primary Installer: `PROBHAT-FERI-Setup.exe`
- Later Installer Package: `PROBHAT-FERI.msi`
- Optional Portable Package: `PROBHAT-FERI-Portable.zip`

## Preserved Assets

The original Android IME source code (`app/`, `build.gradle.kts`, `settings.gradle.kts`, `gradle/`, `gradlew`) and the web companion viewer (`src/`, `index.html`, `package.json`, `vite.config.ts`) remain intact in this repository. The Android APK workflow is preserved as `.github/workflows/android-debug-apk.yml.disabled`.
