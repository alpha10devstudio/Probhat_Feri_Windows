# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Phase 12 — Installer ও Final Release (কোড, ইনস্টলার স্ক্রিপ্ট ও CI প্যাকেজিং সম্পন্ন; Windows GitHub Actions রিলিজ আর্টিফ্যাক্ট যাচাই বাকি)**

Phase 01–11 প্রজেক্ট মালিকের মাধ্যমে Windows GitHub Actions-এ সফলভাবে যাচাইকৃত হয়েছে (VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)। Phase 12-এ Inno Setup 6 (`PROBHAT-FERI-Setup.exe`), WiX v4 (`PROBHAT-FERI.msi`), `PROBHAT-FERI-Portable.zip`, CMake ইনস্টল রুলস, TSF রেজিস্ট্রেশন/আনরেজিস্ট্রেশন, লাইসেন্স-অনুমোদিত ফন্ট হেল্পার, ডিপেন্ডেন্সি চেক ও সেফ আনইনস্টল স্ক্রিপ্ট যুক্ত করা হয়েছে।

## প্রধান সিদ্ধান্ত ও বর্তমান অবস্থা

1. **Android APK বিল্ড ওয়ার্কফ্লো নিষ্ক্রিয় রাখা হয়েছে:** `.github/workflows/android-debug-apk.yml.disabled` (অক্ষত সংরক্ষিত)।
2. **Android-এর পুরোনো সোর্স কোড সংরক্ষিত আছে:** `app/`, `build.gradle.kts`, `settings.gradle.kts`, `gradle/`, `gradlew`, `gradle.properties` সহ সব ফাইল অক্ষত।
3. **Windows Desktop Application এখন প্রধান উন্নয়ন লক্ষ্য:** C++20, CMake, MSVC এবং Windows TSF ভিত্তিক Native Windows IME।
4. **Windows Build ও Authenticode Signing ওয়ার্কফ্লো সক্রিয়:** `.github/workflows/windows-build.yml` (`windows-latest`, `ilammy/msvc-dev-cmd@v1`, `Ninja` + `cl.exe`, `vswhere` ফলব্যাক; `WINDOWS_PFX_BASE64` ও `WINDOWS_PFX_PASSWORD` সিক্রেটস দিয়ে `ProbhatFeri.exe`, `ProbhatFeriIme.dll`, এবং `PROBHAT-FERI-Setup.exe` ডিজিটাল সাইনিং যুক্ত)।
5. **চূড়ান্ত বিতরণযোগ্য আউটপুট:** প্রথম পর্যায়ে **`PROBHAT-FERI-Setup.exe`** এবং পরবর্তীতে **`PROBHAT-FERI.msi`** (ঐচ্ছিক `PROBHAT-FERI-Portable.zip`; PDB শুধু ডিবাগিংয়ের জন্য)।

## সম্পন্ন কাজসমূহ

### Pre-Phase 01 — ডকুমেন্টেশন ও ওয়ার্কফ্লো
- `docs/MASTER_PROMPT.md`, `docs/PROJECT_STATUS.md`, `docs/TECHNICAL_ARCHITECTURE.md`, `docs/PROJECT_STRUCTURE.md` তৈরি ও আপডেট।
- Android APK ওয়ার্কফ্লো নিষ্ক্রিয় ও Windows বিল্ড ওয়ার্কফ্লো তৈরি।

### Phase 01 — Project Foundation (সম্পন্ন ও যাচাইকৃত)
- অনুমোদিত ফোল্ডার কাঠামো, `CMakeLists.txt`, `README.md`, `Configuration/*.json`, `Shared/*.h`, `FoundationInterfaceTests.cpp`।
- Windows GitHub Actions বিল্ড ও টেস্ট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 02 — Main Controller (সম্পন্ন ও যাচাইকৃত)
- `MainController/{StateManager,EngineManager,HotkeyManager,InputRouter,Controller}.{h,cpp}` এবং `MainControllerTests.cpp`।
- Windows GitHub Actions বিল্ড ও টেস্ট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 03 — Windows IME Foundation (সম্পন্ন ও যাচাইকৃত)
- `WindowsIME/{InputMethodRegistration,EditSession,TextStore,CompositionManager,TSFIntegration,TextService}.{h,cpp}`, `WindowsIME/ProbhatFeriIme.def`, এবং `Tests/IntegrationTests/WindowsImeCoreTests.cpp`।
- Windows GitHub Actions-এ `ProbhatFeriIme.dll` ও ৩টি CTest স্যুট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 04 — PROBHAT FERI Engine (সম্পন্ন ও যাচাইকৃত)
- `Engines/ProvatFeri/{ProvatConfig,KeyMapping,Composer,ProvatEngine}.{h,cpp}` এবং `Tests/ProvatFeriTests/ProvatFeriEngineTests.cpp`।
- Windows GitHub Actions-এ `probhat_feri_engine_provat` ও ৪টি CTest স্যুট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 05 — BIJOY 52 Engine (সম্পন্ন ও যাচাইকৃত — ইউনিকোড মোড)
- `Engines/Bijoy52/{BijoyConfig,KeyMapping,Composer,EncodingConverter,BijoyEngine}.{h,cpp}` এবং `Tests/Bijoy52Tests/Bijoy52EngineTests.cpp`।
- Windows GitHub Actions-এ `probhat_feri_engine_bijoy` ও ৫টি CTest স্যুট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)। `ClassicAnsi` মোডের জন্য যাচাইকৃত SutonnyMJ ANSI বাইট টেবিল ঐচ্ছিকভাবে পরে `LoadMappingTable()` দিয়ে যুক্ত করা যাবে।

### Phase 06 — ENGLISH Engine (সম্পন্ন ও যাচাইকৃত)
- `Engines/English/{EnglishConfig,EnglishEngine}.{h,cpp}` এবং `Tests/EnglishTests/EnglishEngineTests.cpp`।
- Windows GitHub Actions-এ `probhat_feri_engine_english` ও ৬টি CTest স্যুট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 07 — Engine Switching ও Hotkeys (সম্পন্ন ও যাচাইকৃত)
- `MainController/HotkeyManager.{h,cpp}`, `WindowsIME/Win32HotkeyBackend.{h,cpp}`, `WindowsIME/TSFIntegration.{h,cpp}`, `WindowsIME/TextService.{h,cpp}`, `Tests/IntegrationTests/EngineSwitchingTests.cpp` এবং আপডেটকৃত `WindowsImeCoreTests.cpp`।
- Windows GitHub Actions-এ `ProbhatFeriIme.dll` ও ৭টি CTest স্যুট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 08 — Font Management (সম্পন্ন ও যাচাইকৃত)
- `FontManager/{FontScanner,FontFallback,FontSelector,FontInstaller,FontUninstaller,FontController}.{h,cpp}`, `Installer/FontLicense/FONT_LICENSES.md`, `Tests/FontTests/FontManagerTests.cpp`, এবং আপডেটকৃত `Configuration/FontConfig.json`।
- Windows GitHub Actions-এ `probhat_feri_font_manager` ও ৮টি CTest স্যুট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 09 — Settings System (সম্পন্ন ও যাচাইকৃত)
- `Settings/{GeneralSettings,LayoutSettings,FontSettings,HotkeySettings,UserPreferences,SettingsController}.{h,cpp}` এবং `Tests/IntegrationTests/SettingsTests.cpp`।
- Windows GitHub Actions-এ `probhat_feri_settings` ও ৯টি CTest স্যুট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 10 — User Interface (সম্পন্ন ও যাচাইকৃত)
- `Resources/Languages/UiStrings.{h,cpp}`, `Resources/UI/{AppViewModel,DesktopWindow}.{h,cpp}`, `Resources/UI/Main.cpp`, ও `Tests/IntegrationTests/UiViewModelTests.cpp`।
- Windows GitHub Actions-এ `ProbhatFeri.exe`, `ProbhatFeriIme.dll`, ও ১০টি CTest স্যুট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 11 — Testing ও Optimization (সম্পন্ন ও যাচাইকৃত)
- হট-পাথ `cachedEnglishEngine_` অপ্টিমাইজেশন, Bijoy `র + ZWJ + ্` ব্যাকস্পেস ফিক্স, `ResetToDefaultBindings()` রোলব্যাক, ১ MiB ফাইল-সাইজ সীমা, `EndToEndBenchmarkTests`, এবং `docs/TESTING_CHECKLIST.md`।
- Windows GitHub Actions-এ `ProbhatFeri.exe`, `ProbhatFeriIme.dll`, ও ১১টি CTest স্যুট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 12 — Installer ও Final Release (কোড ও CI প্যাকেজিং প্রস্তুত; Windows আর্টিফ্যাক্ট যাচাই বাকি)
- `Installer/Setup/ProbhatFeri.iss` — Inno Setup 6 স্ক্রিপ্ট (`PROBHAT-FERI-Setup.exe`), স্থির প্রোডাক্ট `AppId`, অ্যাডমিন TSF COM রেজিস্ট্রেশন/আনরেজিস্ট্রেশন, আপগ্রেড সমর্থন, PDB ও অননুমোদিত ফন্টমুক্ত।
- `Installer/Setup/ProbhatFeri.wxs` — পরবর্তী পর্যায়ের **`PROBHAT-FERI.msi`** প্যাকেজের জন্য WiX Toolset v4 সংজ্ঞা।
- `Installer/IMERegistration/{register-ime,unregister-ime}.ps1` — এলিভেটেড `regsvr32` হেল্পার।
- `Installer/FontInstallation/install-fonts.ps1` — কঠোর লাইসেন্স অ্যালাওলিস্ট (`NotoSansBengali`, `HindSiliguri`, `Inter`, `Roboto`; `SutonnyMJ` ও `Nikosh` বাদ)।
- `Installer/Dependencies/check-dependencies.ps1` — Windows 10/11 x64 ও VC++ রানটাইম যাচাই।
- `Installer/Uninstaller/uninstall-cleanup.ps1` — অ্যাপ বন্ধ করা, TSF আনরেজিস্ট্রেশন, ঐচ্ছিক ইউজার ডেটা অপসারণ (সিস্টেম/পূর্বের ইউজার ফন্ট অক্ষত)।
- `CMakeLists.txt` — `install()` রুলস (`bin/`, `Configuration/`, `licenses/`, `scripts/`; কোনো PDB বা টেস্ট বাইনারি নয়)।
- `.github/workflows/windows-build.yml` — `cmake --install` স্টেজিং, `PROBHAT-FERI-Portable.zip`, এবং Inno Setup (`ISCC.exe`) দিয়ে `PROBHAT-FERI-Setup.exe` বিল্ড ও আর্টিফ্যাক্ট আপলোড।

## অমীমাংসিত/বাকি কাজ (১২-ফেজ রোডম্যাপ)

- [x] Phase 01 — Project Foundation
- [x] Phase 02 — Main Controller
- [x] Phase 03 — Windows IME Foundation
- [x] Phase 04 — PROBHAT FERI Engine
- [x] Phase 05 — BIJOY 52 Engine (ইউনিকোড মোড যাচাইকৃত; ClassicAnsi বাইট টেবিল ঐচ্ছিকভাবে পরে লোডযোগ্য)
- [x] Phase 06 — ENGLISH Engine
- [x] Phase 07 — Engine Switching ও Hotkeys
- [x] Phase 08 — Font Management
- [x] Phase 09 — Settings System
- [x] Phase 10 — User Interface
- [x] Phase 11 — Testing ও Optimization
- [ ] Phase 12 — Installer ও Final Release (GitHub Actions-এ `PROBHAT-FERI-Setup.exe` ও `PROBHAT-FERI-Portable.zip` যাচাই বাকি)

## তৈরি বা পরিবর্তিত ফাইলসমূহ (Phase 12)

- তৈরি: `Installer/Setup/ProbhatFeri.iss`, `Installer/Setup/ProbhatFeri.wxs`
- তৈরি: `Installer/IMERegistration/register-ime.ps1`, `Installer/IMERegistration/unregister-ime.ps1`
- তৈরি: `Installer/FontInstallation/install-fonts.ps1`
- তৈরি: `Installer/Dependencies/check-dependencies.ps1`
- তৈরি: `Installer/Uninstaller/uninstall-cleanup.ps1`
- আপডেট: `CMakeLists.txt`, `.github/workflows/windows-build.yml`, `README.md`, `docs/PROJECT_STATUS.md`
- অপসারিত: `Installer/{Setup,IMERegistration,FontInstallation,Dependencies,Uninstaller}/.gitkeep`

## বিল্ড ও টেস্ট ফলাফল

- **Phase 01–11 Windows GitHub Actions:** সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন; VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0, ১১টি CTest স্যুট পাস)।
- **Phase 12 কনফিগারেশন ও নিরাপত্তা যাচাই:**
  - `Configuration/*.json` (৩টি): বৈধ।
  - `Installer/Setup/ProbhatFeri.wxs`: বৈধ XML।
  - `Installer/` ও `FontManager/`-এ কোনো `.pdb` বা অননুমোদিত `.ttf`/`.otf`/`.ttc` ফন্ট ফাইল নেই।
  - Android ও Web ফাইল সম্পূর্ণ অক্ষত।
- **Phase 12 Windows GitHub Actions (`PROBHAT-FERI-Setup.exe` + `PROBHAT-FERI-Portable.zip`):** যাচাই বাকি।

## জ্ঞাত সীমাবদ্ধতা ও রিলিজ-পূর্ব ম্যানুয়াল কাজ

1. বাস্তব Windows 10 ও Windows 11 মেশিনে `PROBHAT-FERI-Setup.exe` ইনস্টল/আপগ্রেড/আনইনস্টল ও Notepad/Word/Browser/AltGr ম্যানুয়াল QA (`docs/TESTING_CHECKLIST.md`) সম্পন্ন করা বাকি।
2. রিপোজিটরিতে এখনো কোনো `.ttf`/`.otf`/`.ttc` ফন্ট বাইনারি যুক্ত করা হয়নি; `SutonnyMJ` লিখিত অনুমতি ছাড়া বান্ডেল করা যাবে না এবং `Nikosh`-এর পুনর্বিতরণ লাইসেন্স যাচাই বাকি।
3. সংযুক্ত PDF-এ **SutonnyMJ CP1252 লিগ্যাসি ANSI বাইট-ম্যাপিং টেবিল** নেই; `ClassicAnsi` মোডের জন্য যাচাইকৃত টেবিল ঐচ্ছিকভাবে পরে সরবরাহ করতে হবে।
4. Android সোর্সে ৪টি `PROBHAT FERI` কী (`KeyQ`, `KeyW`, `KeyP`, `KeyF`) `verified = false` চিহ্নিত আছে।
5. পাবলিক ডিস্ট্রিবিউশনের আগে কোড সাইনিং (Authenticode) যুক্ত করা উচিত।

## পরবর্তী কাজের ধাপ

GitHub Actions-এ push করে **`PROBHAT-FERI-Setup.exe`** ও **`PROBHAT-FERI-Portable.zip`** আর্টিফ্যাক্ট যাচাই করুন এবং বাস্তব Windows 10/11 মেশিনে `docs/TESTING_CHECKLIST.md` অনুযায়ী চূড়ান্ত ম্যানুয়াল QA সম্পন্ন করুন।


---

## Section 13 — Application Startup, Floating Bar Launch, Windows Auto-Start ও Approved Fonts (সম্পন্ন — Windows বাস্তব QA বাকি)

- **নির্দেশনা সংরক্ষিত:** `docs/MASTER_PROMPT.md`-এর শেষে Section 13 সম্পূর্ণভাবে যুক্ত করা হয়েছে।
- **অনুমোদিত ৪টি ওপেন-সোর্স ফন্ট ডাউনলোড ও সংযুক্ত (৯টি static `.ttf` + অফিশিয়াল লাইসেন্স ফাইল):**
  - `Noto Sans Bengali` (`Regular`, `Bold`, `OFL.txt` — SIL OFL 1.1) → `FontManager/ProvatFeriFonts/NotoSansBengali/`
  - `Hind Siliguri` (`Regular`, `Medium`, `Bold`, `OFL.txt` — SIL OFL 1.1) → `FontManager/ProvatFeriFonts/HindSiliguri/`
  - `Inter` (`Regular`, `Bold`, `OFL.txt` — SIL OFL 1.1) → `FontManager/EnglishFonts/Inter/`
  - `Roboto` (`Regular`, `Bold`, `LICENSE.txt` — Apache 2.0) → `FontManager/EnglishFonts/Roboto/`
  - **বাদ রাখা হয়েছে:** `SutonnyMJ` (প্রোপ্রাইটারি) এবং `Nikosh` (লাইসেন্স অযাচাইকৃত)।
- **প্রকৃত Logo Icon:** বিদ্যমান `app/src/main/res/mipmap-*/ic_launcher_round.png` থেকে ৫-সাইজ (48/72/96/144/192) `Resources/Icons/probhat_feri.ico` তৈরি করে `Resources/UI/ProbhatFeri.rc` ও `ProbhatFeri.iss`-এ যুক্ত করা হয়েছে।
- **Startup, Floating Bar ও Taskbar Mode (`Settings/GeneralSettings.{h,cpp}`, `Settings/UserPreferences.cpp`, `Resources/UI/AppLifecycle.{h,cpp}`, `Resources/UI/FloatingBarWindow.{h,cpp}`, `Resources/UI/DesktopWindow.{h,cpp}`, `Resources/UI/Main.cpp`):**
  - কোনো বড় Main/Settings Window স্বয়ংক্রিয়ভাবে খোলে না; Default Startup Mode = **Floating Bar Mode**।
  - `FloatingBarWindow`: non-activating (`WS_EX_NOACTIVATE`), always-on-top, draggable, প্রকৃত লোগো, `প্রভাত` / `বিজয়` / `EN`, Settings, Taskbar Mode সুইচ, ও Exit বোতাম; ড্র্যাগ করা অবস্থান সংরক্ষিত থাকে।
  - `Taskbar Mode`: শুধু প্রকৃত `PROBHAT FERI` লোগো আইকন; ক্লিক করলে পপআপ মেনু। Floating Bar ও Taskbar Mode কখনো একসাথে সক্রিয় হয় না।
  - Settings Window বন্ধ করলে (`WM_CLOSE`) এটি লুকিয়ে যায়—ব্যাকগ্রাউন্ড কন্ট্রোলার ও সক্রিয় মোড চালু থাকে।
  - **Exit Confirmation:** বন্ধ করার আগে নিশ্চিতকরণ ডায়ালগ (`MessageBoxW`) দেখায়।
  - **Windows Auto-Start (`Settings/StartupManager.{h,cpp}`):** `HKCU\Software\Microsoft\Windows\CurrentVersion\Run` ভিত্তিক নিরাপদ per-user রেজিস্ট্রেশন (`Start PROBHAT FERI with Windows`), ব্যর্থ হলে ত্রুটি প্রদর্শন ও রোলব্যাক।
- **টেস্ট ফলাফল (স্থানীয় Linux GCC `-O2 -Wall -Wextra -Wpedantic -Werror`):**
  - `EndToEndBenchmarkTests`, `UiViewModelTests`, `SettingsTests`, `FontManagerTests` — সব ০ failure-এ পাস।
  - **Windows 10 ও Windows 11-এ বাস্তব GitHub Actions বিল্ড এবং ম্যানুয়াল পরীক্ষা এখনো বাকি।**
