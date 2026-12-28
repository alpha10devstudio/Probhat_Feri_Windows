# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Phase 10 — User Interface (কোড ও Linux GCC টেস্ট সম্পন্ন; Windows GitHub Actions যাচাই বাকি)**

Phase 01–09 প্রজেক্ট মালিকের মাধ্যমে Windows GitHub Actions-এ সফলভাবে যাচাইকৃত হয়েছে (VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)। Phase 10-এ দ্বিভাষিক (`bn-BD`/`en-US`) পোর্টেবল `AppViewModel` এবং নেটিভ Win32 ডেস্কটপ সেটিংস ও সিস্টেম ট্রে অ্যাপ (`ProbhatFeri.exe`) যুক্ত করা হয়েছে।

## প্রধান সিদ্ধান্ত ও বর্তমান অবস্থা

1. **Android APK বিল্ড ওয়ার্কফ্লো নিষ্ক্রিয় করা হয়েছে:** `.github/workflows/android-debug-apk.yml.disabled` (অক্ষত সংরক্ষিত)।
2. **Android-এর পুরোনো সোর্স কোড সংরক্ষিত আছে:** `app/`, `build.gradle.kts`, `settings.gradle.kts`, `gradle/`, `gradlew`, `gradle.properties` সহ সব ফাইল অক্ষত।
3. **Windows Desktop Application এখন প্রধান উন্নয়ন লক্ষ্য:** C++20, CMake, MSVC এবং Windows TSF ভিত্তিক Native Windows IME।
4. **Windows Build ওয়ার্কফ্লো সক্রিয় ও কার্যকর:** `.github/workflows/windows-build.yml` (`windows-latest`, `ilammy/msvc-dev-cmd@v1`, `Ninja` + `cl.exe`, `vswhere` ফলব্যাক)।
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

### Phase 10 — User Interface (কোড ও GCC টেস্ট সম্পন্ন; Windows যাচাই বাকি)
- `Resources/Languages/UiStrings.{h,cpp}` — সম্পূর্ণ দ্বিভাষিক (`bn-BD` বাংলা ও `en-US` English) স্ট্রিং ক্যাটালগ।
- `Resources/UI/AppViewModel.{h,cpp}` — OS-স্বাধীন প্রেজেন্টেশন স্তর (ইঞ্জিন লজিক ও TSF থেকে আলাদা): সক্রিয় লেআউট প্রদর্শন/পরিবর্তন, স্বাধীন ফন্ট প্রিভিউ ও লাইসেন্স নোটিশ, সাধারণ/লেআউট সেটিংস, কনফ্লিক্ট-সচেতন শর্টকাট আপডেট, রিসেট, সেভ/লোড এবং অ্যাপ তথ্য।
- `Resources/UI/DesktopWindow.{h,cpp}` ও `Resources/UI/Main.cpp` — নেটিভ Win32 Unicode ডেস্কটপ সেটিংস উইন্ডো (`ProbhatFeri.exe`): DPI-স্কেলড ফন্ট, বাম সাইডবার ন্যাভিগেশন (লেআউট, ফন্ট, সাধারণ, শর্টকাট, সম্পর্কে), লাইভ বাংলা/ইংরেজি ফন্ট প্রিভিউ, Common Controls v6 ভিজ্যুয়াল স্টাইল, সিঙ্গেল-ইনস্ট্যান্স মিউটেক্স, ও সিস্টেম ট্রে (`Shell_NotifyIconW`) দ্রুত লেআউট সুইচ মেনু।
- `Tests/IntegrationTests/UiViewModelTests.cpp` এবং `CMakeLists.txt`-এ `probhat_feri_ui_core`, `probhat_feri_app` (`ProbhatFeri.exe`) ও `ui_viewmodel_tests` যুক্ত।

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
- [ ] Phase 10 — User Interface (GitHub Actions-এ MSVC/`ProbhatFeri.exe` ও ১০টি CTest যাচাই বাকি)
- [ ] Phase 11 — Testing ও Optimization
- [ ] Phase 12 — Installer ও Final Release (`PROBHAT-FERI-Setup.exe`, পরবর্তীতে `PROBHAT-FERI.msi`)

## তৈরি বা পরিবর্তিত ফাইলসমূহ (Phase 10)

- তৈরি: `Resources/Languages/UiStrings.{h,cpp}` (`Resources/Languages/.gitkeep` অপসারিত)
- তৈরি: `Resources/UI/AppViewModel.{h,cpp}`, `Resources/UI/DesktopWindow.{h,cpp}`, `Resources/UI/Main.cpp` (`Resources/UI/.gitkeep` অপসারিত)
- তৈরি: `Tests/IntegrationTests/UiViewModelTests.cpp`
- আপডেট: `CMakeLists.txt`, `docs/PROJECT_STATUS.md`

## বিল্ড ও টেস্ট ফলাফল

- **Phase 01–09 Windows GitHub Actions:** সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন; VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)।
- **Phase 10 Linux `g++ 12.2.0` (`-std=c++20 -Wall -Wextra -Wpedantic -Werror`):**
  - `FoundationInterfaceTests`: পাস (`0 failures`)
  - `MainControllerTests`: পাস (`0 failures`)
  - `WindowsImeCoreTests`: পাস (`0 failures`)
  - `ProvatFeriEngineTests`: পাস (`0 failures`)
  - `Bijoy52EngineTests`: পাস (`0 failures`)
  - `EnglishEngineTests`: পাস (`0 failures`)
  - `EngineSwitchingTests`: পাস (`0 failures`)
  - `FontManagerTests`: পাস (`0 failures`)
  - `SettingsTests`: পাস (`0 failures`)
  - `UiViewModelTests`: পাস (`0 failures`)
- **Phase 10 Windows GitHub Actions (`ProbhatFeri.exe` + `ProbhatFeriIme.dll` + ১০টি `CTest`):** যাচাই বাকি।

## জ্ঞাত সীমাবদ্ধতা ও অনুপস্থিত নির্ভরতা

1. এই কনটেইনারে Windows SDK ও MSVC নেই — `DesktopWindow.cpp` ও `Main.cpp`-এর Win32 GUI/Tray অংশ (`CreateWindowExW`, `GetDpiForWindow`, `Shell_NotifyIconW`, `InitCommonControlsEx`) GitHub Actions (`windows-latest`) রানারে যাচাই করতে হবে।
2. রিপোজিটরিতে এখনো কোনো `.ttf`/`.otf`/`.ttc` ফন্ট বাইনারি যুক্ত করা হয়নি; `SutonnyMJ` অনুমতি ছাড়া বান্ডেল করা যাবে না এবং `Nikosh`-এর পুনর্বিতরণ লাইসেন্স যাচাই বাকি।
3. সংযুক্ত PDF-এ **SutonnyMJ CP1252 লিগ্যাসি ANSI বাইট-ম্যাপিং টেবিল** নেই; `ClassicAnsi` মোড ব্যবহারের জন্য যাচাইকৃত টেবিল (`LoadMappingTable`) ঐচ্ছিকভাবে পরে সরবরাহ করতে হবে।
4. Windows-এ IME কেবল টেক্সট ইনপুট ও নিজের UI প্রিভিউ ফন্ট নিয়ন্ত্রণ করে; অন্য অ্যাপের (Notepad/Word/Browser) ডকুমেন্ট ফন্ট জোর করে পরিবর্তন করে না।

## পরবর্তী কাজের ধাপ

GitHub Actions-এ Phase 10 (`ProbhatFeri.exe`, `ProbhatFeriIme.dll`, এবং ১০টি CTest স্যুট) সফল হলে **Phase 11 — Testing ও Optimization** শুরু করা হবে।
