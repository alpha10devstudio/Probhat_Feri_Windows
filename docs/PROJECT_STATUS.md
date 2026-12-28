# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Phase 05 — BIJOY 52 Engine (কোড ও Linux GCC টেস্ট সম্পন্ন; Windows GitHub Actions যাচাই বাকি)**

Phase 01–04 প্রজেক্ট মালিকের মাধ্যমে Windows GitHub Actions-এ সফলভাবে যাচাইকৃত হয়েছে (VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)। Phase 05-এ প্রজেক্ট মালিক প্রদত্ত অফিসিয়াল **বিজয় নির্দেশিকা ২০২৫ সংস্করণ** (`Bijoy_Bangla_Typing_Nirdeshika__1__25926290.pdf`, পৃষ্ঠা ২, ৪–৫, ৯–১২, ২৭) থেকে যাচাইকৃত BIJOY 52 কী ম্যাপিং, কম্পোজার, টেবিল-ড্রিভেন `EncodingConverter` এবং স্বাধীন `BijoyEngine` বাস্তবায়ন করা হয়েছে।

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

### Phase 05 — BIJOY 52 Engine (কোড ও GCC টেস্ট সম্পন্ন; Windows যাচাই বাকি)
- রেফারেন্স: `public/assets/aistudio/Bijoy_Bangla_Typing_Nirdeshika__1__25926290.pdf` (বিজয় নির্দেশিকা ২০২৫ সংস্করণ, পৃষ্ঠা ২, ৪–৫, ৯–১২, ২৭)।
- `Engines/Bijoy52/BijoyConfig.{h,cpp}` — স্বাধীন কনফিগারেশন (`Unicode` ও `ClassicAnsi` মোড, প্রি-কার, রেফ, কম্পোজিট কার, লিংক-কী স্বরবর্ণ, `র‍্য` ZWJ অপশন, ডিফল্ট ফন্ট `SutonnyMJ`)।
- `Engines/Bijoy52/KeyMapping.{h,cpp}` — ২৬টি অক্ষর কী (`Q`–`M`), ১০টি সংখ্যা কী (`0`–`9`), এবং ১১টি পাংচুয়েশন কী (`\`, `[`, `]`, `;`, `'`, `,`, `.`, `/`, `` ` ``, `-`, `=`) যাচাইকৃত ম্যাপিং। `Shift+6` (পৃষ্ঠা ১১-এ অনুপস্থিত), অ-ইউনিকোড প্রাচীন চিহ্ন, এবং SutonnyMJ ANSI বাইনারি বাইট টেবিল সৎভাবে অযাচাইকৃত হিসেবে নথিভুক্ত।
- `Engines/Bijoy52/Composer.{h,cpp}` — সম্পূর্ণ স্বাধীন Bijoy 52 টাইপিং নিয়ম: লিংক কী `g` (স্বরবর্ণ `আ..ঔ`, `॥`, ল-ফলা `g+Shift+V`, `×`, `÷`, `ৱ`, `ৰ`), প্রি-কার আগে টাইপ করার ক্রম (`d+j` → `কি`, `d+j+g+Shift+N` → `ক্ষি`), `ে+া` → `ো`, `ে+ৗ` → `ৌ`, `অ+া` → `আ`, র-ফলা (`z`), য-ফলা (`Shift+Z`), `র+য-ফলা` ZWJ (`র‍্যাব`), পোস্ট-কনসোন্যান্ট রেফ (`Shift+A`, পৃষ্ঠা ৯ ও ২৭), এবং ক্লাস্টার-সচেতন ব্যাকস্পেস।
- `Engines/Bijoy52/EncodingConverter.{h,cpp}` — `IEncodingConverter` বাস্তবায়ন: টেবিল-ড্রিভেন `ConvertToUnicode`/`ConvertFromUnicode` (`LoadMappingTable` প্লাগ-ইন API), বিশুদ্ধ ইউনিকোড ভিজ্যুয়াল ↔ লজিক্যাল প্রি-কার রিঅর্ডারিং হেল্পার। PDF-এ SutonnyMJ CP1252 বাইনারি বাইট টেবিল না থাকায় কোনো কাল্পনিক বাইট ম্যাপিং তৈরি করা হয়নি; টেবিল ছাড়া বাংলা রূপান্তরে স্পষ্ট `StatusCode::Unsupported` ফেরত দেয়।
- `Engines/Bijoy52/BijoyEngine.{h,cpp}` — স্বাধীন `IEngine` বাস্তবায়ন, নিজস্ব প্রাইভেট কম্পোজিশন বাফার, `CapsLock` সুরক্ষা, `Ctrl`/`Alt`/`AltGr`/`Meta` পাস-থ্রু, `ClassicAnsi` মোডে টেবিল না থাকলে খালি কমিট ও `Unsupported` স্ট্যাটাস।
- `Tests/Bijoy52Tests/Bijoy52EngineTests.cpp` — কী ম্যাপিং, স্বরবর্ণ, প্রি-কার, যুক্তাক্ষর/ফলা/রেফ, এনকোডিং কনভার্টার রাউন্ড-ট্রিপ, এবং `ProvatFeri` থেকে সম্পূর্ণ স্বাধীনতা যাচাই।
- `CMakeLists.txt`-এ `probhat_feri_engine_bijoy` (STATIC) এবং `bijoy52_engine_tests` (CTest) যুক্ত করা হয়েছে।

## অমীমাংসিত/বাকি কাজ (১২-ফেজ রোডম্যাপ)

- [x] Phase 01 — Project Foundation
- [x] Phase 02 — Main Controller
- [x] Phase 03 — Windows IME Foundation
- [x] Phase 04 — PROBHAT FERI Engine
- [ ] Phase 05 — BIJOY 52 Engine (GitHub Actions-এ MSVC বিল্ড ও ৫টি CTest যাচাই বাকি; ClassicAnsi-এর জন্য যাচাইকৃত SutonnyMJ বাইট টেবিল ঐচ্ছিকভাবে পরে লোডযোগ্য)
- [ ] Phase 06 — ENGLISH Engine
- [ ] Phase 07 — Engine Switching ও Hotkeys (`RegisterHotKey` / TSF ইন্টিগ্রেশন ও ৩টি ইঞ্জিন ওয়্যারিং)
- [ ] Phase 08 — Font Management (লাইসেন্স যাচাই, স্ক্যানার, সিলেক্টর, প্রিফারেন্স)
- [ ] Phase 09 — Settings System
- [ ] Phase 10 — User Interface
- [ ] Phase 11 — Testing ও Optimization
- [ ] Phase 12 — Installer ও Final Release (`PROBHAT-FERI-Setup.exe`, পরবর্তীতে `PROBHAT-FERI.msi`)

## তৈরি বা পরিবর্তিত ফাইলসমূহ (Phase 05)

- তৈরি: `Engines/Bijoy52/BijoyConfig.h`, `Engines/Bijoy52/BijoyConfig.cpp`
- তৈরি: `Engines/Bijoy52/KeyMapping.h`, `Engines/Bijoy52/KeyMapping.cpp`
- তৈরি: `Engines/Bijoy52/Composer.h`, `Engines/Bijoy52/Composer.cpp`
- তৈরি: `Engines/Bijoy52/EncodingConverter.h`, `Engines/Bijoy52/EncodingConverter.cpp`
- তৈরি: `Engines/Bijoy52/BijoyEngine.h`, `Engines/Bijoy52/BijoyEngine.cpp`
- তৈরি: `Tests/Bijoy52Tests/Bijoy52EngineTests.cpp`
- অপসারণ: `Engines/Bijoy52/.gitkeep`, `Tests/Bijoy52Tests/.gitkeep`
- আপডেট: `CMakeLists.txt`, `Configuration/EngineConfig.json`, `docs/PROJECT_STATUS.md`

## বিল্ড ও টেস্ট ফলাফল

- **Phase 01–04 Windows GitHub Actions:** সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন; VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)।
- **Phase 05 Linux `g++ 12.2.0` (`-std=c++20 -Wall -Wextra -Wpedantic -Werror`):**
  - `FoundationInterfaceTests`: পাস (`0 failures`)
  - `MainControllerTests`: পাস (`0 failures`)
  - `WindowsImeCoreTests`: পাস (`0 failures`)
  - `ProvatFeriEngineTests`: পাস (`0 failures`)
  - `Bijoy52EngineTests`: পাস (`0 failures`)
- **Phase 05 Windows GitHub Actions (`MSVC` + `CTest`):** যাচাই বাকি।

## জ্ঞাত সীমাবদ্ধতা ও অনুপস্থিত নির্ভরতা

1. এই কনটেইনারে Windows SDK ও MSVC নেই — Phase 05-এর প্রকৃত MSVC কম্পাইলেশন ও CTest যাচাই GitHub Actions (`windows-latest`) রানারে করতে হবে।
2. সংযুক্ত PDF-এ (`বিজয় নির্দেশিকা ২০২৫ সংস্করণ`) **SutonnyMJ CP1252 লিগ্যাসি ANSI বাইট-ম্যাপিং টেবিল** নেই। তাই কোনো কাল্পনিক বাইট ম্যাপিং যোগ করা হয়নি। ইউনিকোড মোড (`SutonnyOMJ` / `Noto Sans Bengali` / `Nikosh`) সম্পূর্ণ কার্যকর; `ClassicAnsi` মোড ব্যবহারের জন্য অনুমোদিত SutonnyMJ বাইট টেবিল (`LoadMappingTable`) পরে সরবরাহ করতে হবে।
3. PDF পৃষ্ঠা ১১-এ সাধারণ `Shift+6` অনুপস্থিত (শুধু `g+Shift+6` = `ৠ` রয়েছে) — তাই `Shift+6` সৎভাবে আনম্যাপড রাখা হয়েছে।
4. Phase 07-এ তিনটি ইঞ্জিনকে `TextService`/`TSFIntegration`-এ সম্পূর্ণ সংযুক্ত করা হবে।
5. Phase 08-এর আগে প্রতিটি ফন্টের পুনর্বিতরণ লাইসেন্স যাচাই করতে হবে।

## পরবর্তী কাজের ধাপ

GitHub Actions-এ Phase 05 (`probhat_feri_engine_bijoy` এবং ৫টি CTest স্যুট) সফল হলে **Phase 06 — ENGLISH Engine** শুরু করা হবে।
