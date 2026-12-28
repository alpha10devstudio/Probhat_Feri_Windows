# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Phase 04 — PROBHAT FERI Engine (কোড ও Linux GCC টেস্ট সম্পন্ন; Windows GitHub Actions যাচাই বাকি)**

Phase 01, Phase 02 ও Phase 03 প্রজেক্ট মালিকের মাধ্যমে Windows GitHub Actions-এ সফলভাবে যাচাইকৃত হয়েছে (VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)। Phase 04-এ বিদ্যমান Android সোর্স (`app/src/main/java/com/alpha10/probhatferi/`) থেকে PROBHAT FERI বাংলা ইউনিকোড টাইপিং লজিক C++20-এ পোর্ট করা হয়েছে (`Engines/ProvatFeri/`) এবং `ProvatFeriEngineTests.cpp` সম্পন্ন হয়েছে।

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

### Phase 04 — PROBHAT FERI Engine (কোড ও GCC টেস্ট সম্পন্ন; Windows যাচাই বাকি)
- Android রেফারেন্স থেকে পোর্ট: `layout/ProbhatBanglaLayout.kt`, `typing/UnicodeComposer.kt`, `data/KeyModel.kt`, `ime/ProbhatFeriImeService.kt` (`mapPhysicalKeyToBangla`), এবং `test/.../ProbhatBanglaLayoutTest.kt`।
- `Engines/ProvatFeri/ProvatConfig.{h,cpp}` — PROBHAT FERI-এর স্বাধীন কনফিগারেশন (Bengali digits, double-hasanta `র‍্য`, pre-kar reordering, hasanta-aware backspace, default font)।
- `Engines/ProvatFeri/KeyMapping.{h,cpp}` — ২৬টি অক্ষর কী (`KeyQ`–`KeyM`) এবং আনশিফটেড সংখ্যা (`0`–`9` → `০`–`৯`) ম্যাপিং। Android সোর্সে অযাচাইকৃত ৪টি কী (`KeyQ`, `KeyW`, `KeyP`, `KeyF`) `verified = false` হিসেবে সংরক্ষিত। শিফটেড সংখ্যা সারি ও ফিজিক্যাল পাংচুয়েশন কী (`[ ] \ ' ; , . /`) আনম্যাপড রাখা হয়েছে।
- `Engines/ProvatFeri/Composer.{h,cpp}` — `UnicodeComposer.kt`-এর Rule 0–5: প্রি-কার+হসন্ত+কার → প্রি-কার+স্বরবর্ণ, ডাবল-হসন্ত `র+্+্` → `র‍্য` (`ZWJ` সহ; একক `র+্+য` রেফই থাকে), হসন্ত+কার → স্বরবর্ণ (`আ..ঔ`), `অ+া → আ`, `ে+া → ো`, `ে+ৗ → ৌ`, প্রি-কার রিঅর্ডারিং, এবং হসন্ত/ZWJ-সচেতন ও সারোগেট-সেফ ব্যাকস্পেস দৈর্ঘ্য নির্ণয়।
- `Engines/ProvatFeri/ProvatEngine.{h,cpp}` — `IEngine` বাস্তবায়ন, নিজস্ব প্রাইভেট কম্পোজিশন বাফার, `CapsLock` শিফট-লেয়ার উল্টাবে না, `Ctrl`/`Alt`/`AltGr`/`Meta` পাস-থ্রু, `VK_BACK` (হসন্ত/ZWJ-সচেতন), `VK_ESCAPE`, `VK_SPACE` (কমিট+স্পেস), `VK_RETURN`/`VK_TAB`/নেভিগেশন বাউন্ডারি কী (বর্তমানে কমিট ও কনজিউম; বাস্তব অ্যাপ টেস্টের সময় Phase 11-এ পাস-থ্রু-উইথ-কমিট রিফাইনমেন্ট বিবেচনা করা হবে)।
- `Tests/ProvatFeriTests/ProvatFeriEngineTests.cpp` — কী ম্যাপিং, স্বরবর্ণ/যৌগিক কার, প্রি-কার ও Rule 0, `র‍্য`/রেফ, ব্যাকস্পেস দৈর্ঘ্য, এবং `MainController::Controller` ইন্টিগ্রেশন (`Ctrl+Alt+P`/`E` সুইচে কম্পোজিশন ফ্লাশ) টেস্ট।
- `CMakeLists.txt`-এ `probhat_feri_engine_provat` (STATIC) এবং `provat_feri_engine_tests` (CTest) যুক্ত করা হয়েছে।

## অমীমাংসিত/বাকি কাজ (১২-ফেজ রোডম্যাপ)

- [x] Phase 01 — Project Foundation
- [x] Phase 02 — Main Controller
- [x] Phase 03 — Windows IME Foundation
- [ ] Phase 04 — PROBHAT FERI Engine (GitHub Actions-এ MSVC বিল্ড ও ৪টি CTest যাচাই বাকি)
- [ ] Phase 05 — BIJOY 52 Engine (যাচাইকৃত বিজয় ৫২ স্পেসিফিকেশন ও এনকোডিং রেফারেন্স প্রয়োজন)
- [ ] Phase 06 — ENGLISH Engine
- [ ] Phase 07 — Engine Switching ও Hotkeys (`RegisterHotKey` / TSF ইন্টিগ্রেশন ও ইঞ্জিন ওয়্যারিং)
- [ ] Phase 08 — Font Management (লাইসেন্স যাচাই, স্ক্যানার, সিলেক্টর, প্রিফারেন্স)
- [ ] Phase 09 — Settings System
- [ ] Phase 10 — User Interface
- [ ] Phase 11 — Testing ও Optimization
- [ ] Phase 12 — Installer ও Final Release (`PROBHAT-FERI-Setup.exe`, পরবর্তীতে `PROBHAT-FERI.msi`)

## তৈরি বা পরিবর্তিত ফাইলসমূহ (Phase 04)

- তৈরি: `Engines/ProvatFeri/ProvatConfig.h`, `Engines/ProvatFeri/ProvatConfig.cpp`
- তৈরি: `Engines/ProvatFeri/KeyMapping.h`, `Engines/ProvatFeri/KeyMapping.cpp`
- তৈরি: `Engines/ProvatFeri/Composer.h`, `Engines/ProvatFeri/Composer.cpp`
- তৈরি: `Engines/ProvatFeri/ProvatEngine.h`, `Engines/ProvatFeri/ProvatEngine.cpp`
- তৈরি: `Tests/ProvatFeriTests/ProvatFeriEngineTests.cpp`
- অপসারণ: `Engines/ProvatFeri/.gitkeep`, `Tests/ProvatFeriTests/.gitkeep`
- আপডেট: `CMakeLists.txt`
- আপডেট: `docs/PROJECT_STATUS.md`

## বিল্ড ও টেস্ট ফলাফল

- **Phase 01, Phase 02 ও Phase 03 Windows GitHub Actions:** সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন; VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)।
- **Phase 04 Linux `g++ 12.2.0` (`-std=c++20 -Wall -Wextra -Wpedantic -Werror`):**
  - `FoundationInterfaceTests`: পাস (`0 failures`)
  - `MainControllerTests`: পাস (`0 failures`)
  - `WindowsImeCoreTests`: পাস (`0 failures`)
  - `ProvatFeriEngineTests`: পাস (`0 failures`)
- **Phase 04 Windows GitHub Actions (`MSVC` + `CTest`):** যাচাই বাকি।

## জ্ঞাত সীমাবদ্ধতা ও অনুপস্থিত নির্ভরতা

1. এই কনটেইনারে Windows SDK ও MSVC নেই — Phase 04-এর প্রকৃত MSVC কম্পাইলেশন ও CTest যাচাই GitHub Actions (`windows-latest`) রানারে করতে হবে।
2. Android সোর্স অনুযায়ী ৪টি অক্ষর কী (`KeyQ`, `KeyW`, `KeyP`, `KeyF`) এখনো পর্যালোচনাধীন (`verified = false`), এবং শিফটেড সংখ্যা সারি ও পাংচুয়েশন কী (`[ ] \ ' ; , . /`) আনম্যাপড।
3. `VK_RETURN`, `VK_TAB` ও নেভিগেশন কীগুলো বর্তমানে কম্পোজিশন কমিট করে `consumed = true` ফেরত দেয়; বাস্তব অ্যাপ টেস্টের সময় (Phase 11) প্রয়োজন হলে পাস-থ্রু-উইথ-কমিট আচরণ রিফাইন করা হবে।
4. Phase 05-এর আগে যাচাইকৃত **Bijoy 52** লেআউট স্পেসিফিকেশন ও অনুমোদিত এনকোডিং রেফারেন্স প্রয়োজন।
5. Phase 07-এ তিনটি ইঞ্জিনকে `TextService`/`TSFIntegration`-এ সম্পূর্ণ সংযুক্ত করা হবে।
6. Phase 08-এর আগে প্রতিটি ফন্টের পুনর্বিতরণ লাইসেন্স যাচাই করতে হবে।

## পরবর্তী কাজের ধাপ

GitHub Actions-এ Phase 04 (`probhat_feri_engine_provat` এবং ৪টি CTest স্যুট) সফল হলে **Phase 05 — BIJOY 52 Engine** শুরু করা হবে। Phase 05 শুরুর আগে যাচাইকৃত Bijoy 52 কী ম্যাপিং স্পেসিফিকেশন ও এনকোডিং রেফারেন্স প্রদান করা প্রয়োজন।
