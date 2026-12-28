# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Phase 07 — Engine Switching ও Hotkeys (কোড ও Linux GCC টেস্ট সম্পন্ন; Windows GitHub Actions যাচাই বাকি)**

Phase 01–06 প্রজেক্ট মালিকের মাধ্যমে Windows GitHub Actions-এ সফলভাবে যাচাইকৃত হয়েছে (VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)। Phase 07-এ তিনটি বাস্তব ইঞ্জিন (`ProvatEngine`, `BijoyEngine`, `EnglishEngine`) সরাসরি `TSFIntegration`/`TextService`-এ সংযুক্ত করা হয়েছে, TSF Preserved Keys (`Ctrl+Alt+P/B/E`) ও Win32 `RegisterHotKey` ব্যাকএন্ড যুক্ত করা হয়েছে, এবং নিরাপদ `RebindHotkey` রোলব্যাক ও ১২০ বার র‍্যাপিড সুইচিং স্ট্রেস টেস্ট সম্পন্ন হয়েছে।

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

### Phase 07 — Engine Switching ও Hotkeys (কোড ও GCC টেস্ট সম্পন্ন; Windows যাচাই বাকি)
- `MainController/HotkeyManager.{h,cpp}` — `GetDefaultBinding`, নিরাপদ `RebindHotkey` (নতুন শর্টকাট ব্যর্থ বা দখলকৃত হলে পুরোনো শর্টকাট রোলব্যাক করে অক্ষত রাখে), ও `ResetToDefaultBindings`।
- `WindowsIME/Win32HotkeyBackend.{h,cpp}` — প্রকৃত Win32 `RegisterHotKey`/`UnregisterHotKey` (`MOD_NOREPEAT`), `ERROR_HOTKEY_ALREADY_REGISTERED` কনফ্লিক্ট রিপোর্টিং, নির্ধারিত হটকি আইডি (`0x5046`/`0x4235`/`0x454E`), ও ডেস্ট্রাক্টরে অটো-ক্লিনআপ।
- `WindowsIME/TSFIntegration.{h,cpp}` — `Initialize()`-এ তিনটি বাস্তব ইঞ্জিন আইডেমপোটেন্টলি নিবন্ধন ও `English`-এ শুরু, `English` পাস-থ্রু মোডে `ShouldEatKey` অপ্টিমাইজেশন, `SwitchEngineWithFlush`, ও `HandlePreservedKey` (AltGr সুরক্ষাসহ)।
- `WindowsIME/TextService.{h,cpp}` — `ITfKeystrokeMgr::PreserveKey`/`UnpreserveKey` দিয়ে `GUID_PreservedKey_{ProvatFeri,Bijoy52,English}` নিবন্ধন (`TF_MOD_CONTROL | TF_MOD_ALT`), দখলকৃত শর্টকাটে নীরবে পরিবর্তন না করে নিরাপদে অব্যাহত থাকা, ও `OnPreservedKey`-এ AltGr চেক।
- `Tests/IntegrationTests/EngineSwitchingTests.cpp` এবং আপডেটকৃত `Tests/IntegrationTests/WindowsImeCoreTests.cpp`।
- `CMakeLists.txt`-এ ৩টি ইঞ্জিনকে `probhat_feri_ime_core`-এ লিংক এবং `engine_switching_tests` (CTest) যুক্ত করা হয়েছে।

## অমীমাংসিত/বাকি কাজ (১২-ফেজ রোডম্যাপ)

- [x] Phase 01 — Project Foundation
- [x] Phase 02 — Main Controller
- [x] Phase 03 — Windows IME Foundation
- [x] Phase 04 — PROBHAT FERI Engine
- [x] Phase 05 — BIJOY 52 Engine (ইউনিকোড মোড যাচাইকৃত; ClassicAnsi বাইট টেবিল ঐচ্ছিকভাবে পরে লোডযোগ্য)
- [x] Phase 06 — ENGLISH Engine
- [ ] Phase 07 — Engine Switching ও Hotkeys (GitHub Actions-এ MSVC/`ProbhatFeriIme.dll` ও ৭টি CTest যাচাই বাকি)
- [ ] Phase 08 — Font Management (লাইসেন্স যাচাই, স্ক্যানার, সিলেক্টর, প্রিফারেন্স)
- [ ] Phase 09 — Settings System
- [ ] Phase 10 — User Interface
- [ ] Phase 11 — Testing ও Optimization
- [ ] Phase 12 — Installer ও Final Release (`PROBHAT-FERI-Setup.exe`, পরবর্তীতে `PROBHAT-FERI.msi`)

## তৈরি বা পরিবর্তিত ফাইলসমূহ (Phase 07)

- তৈরি: `WindowsIME/Win32HotkeyBackend.h`, `WindowsIME/Win32HotkeyBackend.cpp`
- তৈরি: `Tests/IntegrationTests/EngineSwitchingTests.cpp`
- আপডেট: `MainController/HotkeyManager.h`, `MainController/HotkeyManager.cpp`
- আপডেট: `WindowsIME/TSFIntegration.h`, `WindowsIME/TSFIntegration.cpp`
- আপডেট: `WindowsIME/TextService.h`, `WindowsIME/TextService.cpp`
- আপডেট: `Tests/IntegrationTests/WindowsImeCoreTests.cpp`
- আপডেট: `CMakeLists.txt`, `docs/PROJECT_STATUS.md`

## বিল্ড ও টেস্ট ফলাফল

- **Phase 01–06 Windows GitHub Actions:** সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন; VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)।
- **Phase 07 Linux `g++ 12.2.0` (`-std=c++20 -Wall -Wextra -Wpedantic -Werror`):**
  - `FoundationInterfaceTests`: পাস (`0 failures`)
  - `MainControllerTests`: পাস (`0 failures`)
  - `WindowsImeCoreTests`: পাস (`0 failures`)
  - `ProvatFeriEngineTests`: পাস (`0 failures`)
  - `Bijoy52EngineTests`: পাস (`0 failures`)
  - `EnglishEngineTests`: পাস (`0 failures`)
  - `EngineSwitchingTests`: পাস (`0 failures`, ১২০ বার র‍্যাপিড সুইচিং স্ট্রেস টেস্টসহ)
- **Phase 07 Windows GitHub Actions (`ProbhatFeriIme.dll` + ৭টি `CTest`):** যাচাই বাকি।

## জ্ঞাত সীমাবদ্ধতা ও অনুপস্থিত নির্ভরতা

1. এই কনটেইনারে Windows SDK ও MSVC নেই — `TextService.cpp`-এর TSF `PreserveKey`/`UnpreserveKey` এবং `Win32HotkeyBackend.cpp`-এর `RegisterHotKey` অংশ GitHub Actions (`windows-latest`) রানারে যাচাই করতে হবে।
2. সংযুক্ত PDF-এ **SutonnyMJ CP1252 লিগ্যাসি ANSI বাইট-ম্যাপিং টেবিল** নেই; `ClassicAnsi` মোড ব্যবহারের জন্য যাচাইকৃত টেবিল (`LoadMappingTable`) ঐচ্ছিকভাবে পরে সরবরাহ করতে হবে।
3. Phase 08-এর আগে প্রতিটি ফন্টের (`Noto Sans Bengali`, `Nikosh`, `Hind Siliguri`, `SutonnyMJ`, `Inter`, `Roboto`) পুনর্বিতরণ লাইসেন্স যাচাই করতে হবে।

## পরবর্তী কাজের ধাপ

GitHub Actions-এ Phase 07 (`ProbhatFeriIme.dll` এবং ৭টি CTest স্যুট) সফল হলে **Phase 08 — Font Management** শুরু করা হবে।
