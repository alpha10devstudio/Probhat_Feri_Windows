# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Phase 11 — Testing ও Optimization (কোড, অডিট ফিক্স, ও Linux GCC `-O2` বেঞ্চমার্ক সম্পন্ন; Windows GitHub Actions যাচাই বাকি)**

Phase 01–10 প্রজেক্ট মালিকের মাধ্যমে Windows GitHub Actions-এ সফলভাবে যাচাইকৃত হয়েছে (VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)। Phase 11-এ কোড অডিট করে ৪টি প্রকৃত বাগ/পারফরম্যান্স উন্নতি করা হয়েছে, ৫০০-সাইকেল র‍্যাপিড সুইচিং স্ট্রেস টেস্ট ও লেটেন্সি বেঞ্চমার্ক যুক্ত করা হয়েছে, এবং Windows 10/11 ম্যানুয়াল QA চেকলিস্ট তৈরি করা হয়েছে।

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

### Phase 10 — User Interface (সম্পন্ন ও যাচাইকৃত)
- `Resources/Languages/UiStrings.{h,cpp}`, `Resources/UI/{AppViewModel,DesktopWindow}.{h,cpp}`, `Resources/UI/Main.cpp`, ও `Tests/IntegrationTests/UiViewModelTests.cpp`।
- Windows GitHub Actions-এ `ProbhatFeri.exe`, `ProbhatFeriIme.dll`, ও ১০টি CTest স্যুট সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 11 — Testing ও Optimization (কোড ও GCC `-O2` টেস্ট সম্পন্ন; Windows যাচাই বাকি)
- **হট-পাথ অপ্টিমাইজেশন:** `WindowsIME/TSFIntegration.{h,cpp}`-এ `cachedEnglishEngine_` ক্যাশ করে প্রতিটি English কি-স্ট্রোক থেকে `dynamic_cast` RTTI লুকআপ অপসারণ।
- **ব্যাকস্পেস এজ-কেস ফিক্স:** `Engines/Bijoy52/Composer.cpp`-এ `র + ZWJ + ্` এর পর ব্যাকস্পেসে অরফান `ZWJ` না রেখে একসাথে ২ ইউনিট মুছে পরিষ্কার `র` রাখা।
- **রোলব্যাক সুরক্ষা ফিক্স:** `MainController/HotkeyManager.cpp`-এর `ResetToDefaultBindings()`-এ কোনো ডিফল্ট শর্টকাট অন্য অ্যাপে দখল থাকলে পূর্ববর্তী কাস্টম শর্টকাট রোলব্যাক করে অক্ষত রাখা।
- **মেমোরি/ফাইল সুরক্ষা:** `Settings/UserPreferences.cpp`-এ ১ MiB ফাইল-সাইজ সীমা (`kMaxPreferencesFileBytes`) যুক্ত করা।
- **স্ট্রেস, বেঞ্চমার্ক ও QA চেকলিস্ট:** `Tests/IntegrationTests/EndToEndBenchmarkTests.cpp` (৫০০-সাইকেল সুইচ স্ট্রেস, রোলব্যাক, ১ MiB সীমা, লেটেন্সি বেঞ্চমার্ক) ও `docs/TESTING_CHECKLIST.md` তৈরি।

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
- [ ] Phase 11 — Testing ও Optimization (GitHub Actions-এ MSVC/`ProbhatFeri.exe`/`ProbhatFeriIme.dll` ও ১১টি CTest যাচাই বাকি)
- [ ] Phase 12 — Installer ও Final Release (`PROBHAT-FERI-Setup.exe`, পরবর্তীতে `PROBHAT-FERI.msi`)

## তৈরি বা পরিবর্তিত ফাইলসমূহ (Phase 11)

- আপডেট: `WindowsIME/TSFIntegration.h`, `WindowsIME/TSFIntegration.cpp`
- আপডেট: `Engines/Bijoy52/Composer.cpp`, `MainController/HotkeyManager.cpp`, `Settings/UserPreferences.cpp`
- তৈরি: `Tests/IntegrationTests/EndToEndBenchmarkTests.cpp`, `docs/TESTING_CHECKLIST.md`
- আপডেট: `CMakeLists.txt`, `docs/PROJECT_STATUS.md`

## বিল্ড ও টেস্ট ফলাফল

- **Phase 01–10 Windows GitHub Actions:** সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন; VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)।
- **Phase 11 Linux `g++ 12.2.0` (`-std=c++20 -O2 -Wall -Wextra -Wpedantic -Werror`):**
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
  - `EndToEndBenchmarkTests`: পাস (`0 failures`)
- **পরিমাপকৃত পারফরম্যান্স (`-O2`, Linux x64):**
  - `ShouldEatKey` (English pass-through, cached pointer): `0.023 us/key`
  - `PROBHAT FERI ProcessInput`: `0.086 us/key`
  - `BIJOY 52 ProcessInput`: `0.081 us/key`
- **Phase 11 Windows GitHub Actions (১১টি `CTest`):** যাচাই বাকি।

## জ্ঞাত সীমাবদ্ধতা ও অনুপস্থিত নির্ভরতা

1. Notepad, Microsoft Word, Edge/Chrome/Firefox, উচ্চ-DPI ও আন্তর্জাতিক AltGr কিবোর্ডে বাস্তব Windows 10/11 ম্যানুয়াল QA (`docs/TESTING_CHECKLIST.md`) এখনো চালানো বাকি।
2. রিপোজিটরিতে এখনো কোনো `.ttf`/`.otf`/`.ttc` ফন্ট বাইনারি যুক্ত করা হয়নি; `SutonnyMJ` অনুমতি ছাড়া বান্ডেল করা যাবে না এবং `Nikosh`-এর পুনর্বিতরণ লাইসেন্স যাচাই বাকি।
3. সংযুক্ত PDF-এ **SutonnyMJ CP1252 লিগ্যাসি ANSI বাইট-ম্যাপিং টেবিল** নেই; `ClassicAnsi` মোড ব্যবহারের জন্য যাচাইকৃত টেবিল (`LoadMappingTable`) ঐচ্ছিকভাবে পরে সরবরাহ করতে হবে।
4. Android সোর্সে ৪টি `PROBHAT FERI` কী (`KeyQ`, `KeyW`, `KeyP`, `KeyF`) `verified = false` চিহ্নিত আছে।

## পরবর্তী কাজের ধাপ

GitHub Actions-এ Phase 11 (১১টি CTest স্যুট) সফল হলে **Phase 12 — Installer ও Final Release** শুরু করা হবে (`PROBHAT-FERI-Setup.exe`, এবং পরবর্তী ধাপের জন্য `PROBHAT-FERI.msi` কনফিগারেশন)।
