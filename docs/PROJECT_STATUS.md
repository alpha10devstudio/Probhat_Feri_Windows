# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Phase 06 — ENGLISH Engine (কোড ও Linux GCC টেস্ট সম্পন্ন; Windows GitHub Actions যাচাই বাকি)**

Phase 01–05 প্রজেক্ট মালিকের মাধ্যমে Windows GitHub Actions-এ সফলভাবে যাচাইকৃত হয়েছে (VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)। Phase 06-এ দুটি বাংলা ইঞ্জিন থেকে সম্পূর্ণ স্বাধীন `EnglishEngine` (স্ট্যান্ডার্ড US-QWERTY, নেটিভ পাস-থ্রু ও এক্সপ্লিসিট ট্রান্সলেশন মোড) এবং তিনটি রিয়েল ইঞ্জিন একসাথে সুইচ করার ইন্টিগ্রেশন টেস্ট সম্পন্ন হয়েছে।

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

### Phase 06 — ENGLISH Engine (কোড ও GCC টেস্ট সম্পন্ন; Windows যাচাই বাকি)
- `Engines/English/EnglishConfig.{h,cpp}` — স্বাধীন কনফিগারেশন (`passThroughMode = true` ডিফল্ট নেটিভ Windows টাইপিংয়ের জন্য, `respectCapsLock = true`, ডিফল্ট ফন্ট `Inter`, সেকেন্ডারি `Roboto`)।
- `Engines/English/EnglishEngine.{h,cpp}` — স্বাধীন `IEngine` বাস্তবায়ন; কোনো কম্পোজিশন বাফার নেই। `passThroughMode = true`-এ সব কী সরাসরি Windows/অ্যাপে পাস-থ্রু হয়; `passThroughMode = false`-এ স্ট্যান্ডার্ড US-QWERTY অনুবাদ (`A–Z`-এ `Shift XOR CapsLock`, সংখ্যা ও ১১টি পাংচুয়েশন কী, `unicodeHint` ফরওয়ার্ডিং, `Ctrl`/`Alt`/`AltGr`/`Meta` ও নেভিগেশন কী পাস-থ্রু)।
- `Tests/EnglishTests/EnglishEngineTests.cpp` — কনফিগ/মেটাডেটা, পাস-থ্রু মোড, এক্সপ্লিসিট QWERTY মোড, এবং **তিনটি বাস্তব ইঞ্জিন (`ProvatEngine`, `BijoyEngine`, `EnglishEngine`)** একসাথে `Controller`-এ নিবন্ধন করে `Ctrl+Alt+P`/`B`/`E` সুইচিং ও জিরো-লিক টেস্ট।
- `CMakeLists.txt`-এ `probhat_feri_engine_english` (STATIC) এবং `english_engine_tests` (CTest) যুক্ত করা হয়েছে।

## অমীমাংসিত/বাকি কাজ (১২-ফেজ রোডম্যাপ)

- [x] Phase 01 — Project Foundation
- [x] Phase 02 — Main Controller
- [x] Phase 03 — Windows IME Foundation
- [x] Phase 04 — PROBHAT FERI Engine
- [x] Phase 05 — BIJOY 52 Engine (ইউনিকোড মোড যাচাইকৃত; ClassicAnsi বাইট টেবিল ঐচ্ছিকভাবে পরে লোডযোগ্য)
- [ ] Phase 06 — ENGLISH Engine (GitHub Actions-এ MSVC বিল্ড ও ৬টি CTest যাচাই বাকি)
- [ ] Phase 07 — Engine Switching ও Hotkeys (`RegisterHotKey` / TSF ইন্টিগ্রেশন ও ৩টি ইঞ্জিন ওয়্যারিং)
- [ ] Phase 08 — Font Management (লাইসেন্স যাচাই, স্ক্যানার, সিলেক্টর, প্রিফারেন্স)
- [ ] Phase 09 — Settings System
- [ ] Phase 10 — User Interface
- [ ] Phase 11 — Testing ও Optimization
- [ ] Phase 12 — Installer ও Final Release (`PROBHAT-FERI-Setup.exe`, পরবর্তীতে `PROBHAT-FERI.msi`)

## তৈরি বা পরিবর্তিত ফাইলসমূহ (Phase 06)

- তৈরি: `Engines/English/EnglishConfig.h`, `Engines/English/EnglishConfig.cpp`
- তৈরি: `Engines/English/EnglishEngine.h`, `Engines/English/EnglishEngine.cpp`
- তৈরি: `Tests/EnglishTests/EnglishEngineTests.cpp`
- অপসারণ: `Engines/English/.gitkeep`, `Tests/EnglishTests/.gitkeep`
- আপডেট: `CMakeLists.txt`, `Configuration/EngineConfig.json`, `docs/PROJECT_STATUS.md`

## বিল্ড ও টেস্ট ফলাফল

- **Phase 01–05 Windows GitHub Actions:** সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন; VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)।
- **Phase 06 Linux `g++ 12.2.0` (`-std=c++20 -Wall -Wextra -Wpedantic -Werror`):**
  - `FoundationInterfaceTests`: পাস (`0 failures`)
  - `MainControllerTests`: পাস (`0 failures`)
  - `WindowsImeCoreTests`: পাস (`0 failures`)
  - `ProvatFeriEngineTests`: পাস (`0 failures`)
  - `Bijoy52EngineTests`: পাস (`0 failures`)
  - `EnglishEngineTests`: পাস (`0 failures`)
- **Phase 06 Windows GitHub Actions (`MSVC` + `CTest`):** যাচাই বাকি।

## জ্ঞাত সীমাবদ্ধতা ও অনুপস্থিত নির্ভরতা

1. এই কনটেইনারে Windows SDK ও MSVC নেই — Phase 06-এর প্রকৃত MSVC কম্পাইলেশন ও CTest যাচাই GitHub Actions (`windows-latest`) রানারে করতে হবে।
2. সংযুক্ত PDF-এ **SutonnyMJ CP1252 লিগ্যাসি ANSI বাইট-ম্যাপিং টেবিল** নেই; `ClassicAnsi` মোড ব্যবহারের জন্য যাচাইকৃত টেবিল (`LoadMappingTable`) ঐচ্ছিকভাবে পরে সরবরাহ করতে হবে।
3. Phase 07-এ তিনটি ইঞ্জিনকে `TextService`/`TSFIntegration`-এ সম্পূর্ণ সংযুক্ত ও Win32 হটকি ব্যাকএন্ড বাস্তবায়ন করা হবে।
4. Phase 08-এর আগে প্রতিটি ফন্টের পুনর্বিতরণ লাইসেন্স যাচাই করতে হবে।

## পরবর্তী কাজের ধাপ

GitHub Actions-এ Phase 06 (`probhat_feri_engine_english` এবং ৬টি CTest স্যুট) সফল হলে **Phase 07 — Engine Switching ও Hotkeys** শুরু করা হবে।
