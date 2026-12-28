# PROBHAT FERI WINDOWS — Phase 11 Testing & QA Checklist

This checklist separates **automated verification** (run on every build via CTest) from **manual Windows 10/11 QA** required before releasing `PROBHAT-FERI-Setup.exe` / `PROBHAT-FERI.msi` in Phase 12.

## 1. Automated Verification (CTest — 11 Suites)

| Suite | Scope | Status |
|---|---|---|
| `FoundationInterfaceTests` | Shared contracts, `EngineId`, `ModifierFlags`, interfaces | Automated |
| `MainControllerTests` | Exclusive engine lifecycle, safe switch, input routing | Automated |
| `WindowsImeCoreTests` | `KeySnapshot`, AltGr handling, `TSFIntegration`, default engine startup | Automated |
| `ProvatFeriEngineTests` | PROBHAT FERI key map, conjuncts, pre-kar, `র‍্য`, Backspace | Automated |
| `Bijoy52EngineTests` | Bijoy 52 Unicode mapping, Reph, composite kar, phala, encoding guard | Automated |
| `EnglishEngineTests` | Standard QWERTY, Shift/CapsLock, punctuation, pass-through | Automated |
| `EngineSwitchingTests` | `Ctrl+Alt+P/B/E`, AltGr safety, rebind rollback, 120 rapid switches | Automated |
| `FontManagerTests` | Scanner catalog, fallback, independent collections, license & uninstall guards | Automated |
| `SettingsTests` | Validation, JSON escaping, corrupt file safety, atomic save, rollback sync | Automated |
| `UiViewModelTests` | Bilingual `bn-BD`/`en-US`, layout switching, font preview, honest notices | Automated |
| `EndToEndBenchmarkTests` | Bijoy ZWJ backspace fix, reset rollback, 1 MiB file cap, 500 switch cycles, latency benchmarks | Automated |

## 2. Manual Windows 10 & Windows 11 QA Checklist

> Must be executed on real Windows 10 and Windows 11 machines with `ProbhatFeriIme.dll` registered and `ProbhatFeri.exe` running.

- [ ] **Registration & Activation**
  - [ ] `regsvr32 ProbhatFeriIme.dll` registers cleanly under elevated privileges and appears under **Language → Bangla (Bangladesh)**.
  - [ ] Unregister (`regsvr32 /u ProbhatFeriIme.dll`) removes COM/TIP registration cleanly without leaving orphan keys.
- [ ] **Application Compatibility**
  - [ ] **Notepad** (Windows 10 classic & Windows 11 tabbed): typing, composition underline, Backspace, Enter, Space commit.
  - [ ] **Microsoft Word**: conjuncts, Reph, `র‍্য`, font switching without mid-word character loss.
  - [ ] **Web Browsers** (Edge, Chrome, Firefox): search box, multi-line `<textarea>`, content-editable fields.
  - [ ] **Windows Search / File Explorer rename**: safe commit on focus loss / Enter / Escape.
- [ ] **Hotkeys & AltGr**
  - [ ] `Ctrl + Alt + P` activates **প্রভাতফেরী**.
  - [ ] `Ctrl + Alt + B` activates **বিজয় ৫২**.
  - [ ] `Ctrl + Alt + E` activates **English**.
  - [ ] External occupied shortcut reports conflict instead of silently changing user preference.
  - [ ] International layout **AltGr** key does not trigger engine switch.
- [ ] **Desktop UI & System Tray (`ProbhatFeri.exe`)**
  - [ ] Live toggle between **বাংলা (`bn-BD`)** and **English (`en-US`)**.
  - [ ] High-DPI scaling (100%, 125%, 150%, 200%) renders cleanly without clipped labels.
  - [ ] Font preview updates independently per engine; saving & reloading persists preferences under `%APPDATA%\ProbhatFeri\user_preferences.json`.
  - [ ] System tray menu switches active layout, opens Settings, and exits cleanly leaving no stray tray icon.
- [ ] **Known Honest Gaps (Tracked for Phase 12 / Future)**
  - [ ] 4 Android `PROBHAT FERI` keys flagged `verified = false` (`KeyQ`, `KeyW`, `KeyP`, `KeyF`) and unmapped shifted digits/punctuation.
  - [ ] Verified **SutonnyMJ CP1252 legacy ANSI byte table** not yet supplied for `Bijoy52` `ClassicAnsi` mode.
  - [ ] Font binaries (`.ttf`/`.otf`) not yet bundled; `SutonnyMJ` requires written authorization; `Nikosh` redistribution license requires verification.
