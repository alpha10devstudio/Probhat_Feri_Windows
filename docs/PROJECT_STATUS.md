# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Phase 02 — Main Controller (Linux GCC-তে কোড ও টেস্ট সম্পন্ন; Windows MSVC/GitHub Actions যাচাই বাকি)**

Phase 01 প্রজেক্ট মালিকের মাধ্যমে Windows GitHub Actions-এ সফলভাবে যাচাইকৃত হয়েছে। Phase 02-এর কেন্দ্রীয় `MainController` মডিউল (`StateManager`, `EngineManager`, `HotkeyManager`, `InputRouter`, `Controller`), `CMakeLists.txt` টার্গেট এবং `MainControllerTests.cpp` সম্পন্ন হয়েছে।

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
- অনুমোদিত ফোল্ডার কাঠামো তৈরি।
- `CMakeLists.txt`, `README.md`, `Configuration/*.json`, `Shared/*.h` (৬টি ইন্টারফেস হেডার) এবং `FoundationInterfaceTests.cpp`।
- Windows GitHub Actions বিল্ড সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।

### Phase 02 — Main Controller (কোড ও GCC টেস্ট সম্পন্ন; Windows যাচাই বাকি)
- `MainController/StateManager.{h,cpp}` — কন্ট্রোলার স্টেট, একক সক্রিয় ইঞ্জিন আইডি, প্রতি-ইঞ্জিন স্টেট, সুইচ গার্ড ও পরিবর্তন কলব্যাক।
- `MainController/EngineManager.{h,cpp}` — `IEngine` মালিকানা, নাল/ডুপ্লিকেট প্রতিরোধ, `InitializeAll`, নিরাপদ রিসেট।
- `MainController/HotkeyManager.{h,cpp}` — ডিফল্ট শর্টকাট (`Ctrl+Alt+P`, `Ctrl+Alt+B`, `Ctrl+Alt+E`), কনফ্লিক্ট ও ডুপ্লিকেট প্রতিরোধ, নীরব পরিবর্তন নিষিদ্ধ, AltGr সুরক্ষা, `CapsLock`/`NumLock` উপেক্ষা, কি-রিপিট/KeyUp উপেক্ষা এবং Phase 07-এর জন্য `IHotkeyBackend` হুক।
- `MainController/InputRouter.{h,cpp}` — হটকি চেক ও কেবল একক সক্রিয় ইঞ্জিনে ইনপুট রাউটিং।
- `MainController/Controller.{h,cpp}` — কেন্দ্রীয় অর্কেস্ট্রেটর, নিরাপদ ইঞ্জিন সুইচ (কম্পোজিশন ফ্লাশ → পূর্ববর্তী ডিঅ্যাক্টিভেট → নতুন অ্যাক্টিভেট), রি-এন্ট্র্যান্সি গার্ড, অ্যাক্টিভেশন ব্যর্থতায় নিরাপদ রিকভারি, `Suspend`/`Resume`/`Shutdown`।
- `CMakeLists.txt`-এ `probhat_feri_main_controller` স্ট্যাটিক লাইব্রেরি ও `main_controller_tests` CTest টার্গেট যুক্ত করা হয়েছে।
- `Tests/IntegrationTests/MainControllerTests.cpp` তৈরি করা হয়েছে।

## অমীমাংসিত/বাকি কাজ (১২-ফেজ রোডম্যাপ)

- [x] Phase 01 — Project Foundation
- [ ] Phase 02 — Main Controller (Windows GitHub Actions-এ MSVC/CTest যাচাই বাকি)
- [ ] Phase 03 — Windows IME Foundation (TSF COM, `TextService`, `TextStore`, `EditSession`, `CompositionManager`, রেজিস্ট্রেশন)
- [ ] Phase 04 — PROBHAT FERI Engine (Android সোর্স থেকে পোর্ট করা)
- [ ] Phase 05 — BIJOY 52 Engine (যাচাইকৃত বিজয় ৫২ স্পেসিফিকেশন ও এনকোডিং রেফারেন্স প্রয়োজন)
- [ ] Phase 06 — ENGLISH Engine
- [ ] Phase 07 — Engine Switching ও Hotkeys (`RegisterHotKey` / TSF ইন্টিগ্রেশন)
- [ ] Phase 08 — Font Management (লাইসেন্স যাচাই, স্ক্যানার, সিলেক্টর, প্রিফারেন্স)
- [ ] Phase 09 — Settings System
- [ ] Phase 10 — User Interface
- [ ] Phase 11 — Testing ও Optimization
- [ ] Phase 12 — Installer ও Final Release (`PROBHAT-FERI-Setup.exe`, পরবর্তীতে `PROBHAT-FERI.msi`)

## তৈরি বা পরিবর্তিত ফাইলসমূহ (Phase 02)

- তৈরি: `MainController/StateManager.h`, `MainController/StateManager.cpp`
- তৈরি: `MainController/EngineManager.h`, `MainController/EngineManager.cpp`
- তৈরি: `MainController/HotkeyManager.h`, `MainController/HotkeyManager.cpp`
- তৈরি: `MainController/InputRouter.h`, `MainController/InputRouter.cpp`
- তৈরি: `MainController/Controller.h`, `MainController/Controller.cpp`
- তৈরি: `Tests/IntegrationTests/MainControllerTests.cpp`
- অপসারণ: `MainController/.gitkeep`
- আপডেট: `CMakeLists.txt`
- আপডেট: `docs/PROJECT_STATUS.md`

## বিল্ড ও টেস্ট ফলাফল

- **Phase 01 Windows GitHub Actions:** সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।
- **Phase 02 Linux `g++ 12.2.0` (`-std=c++20 -Wall -Wextra -Wpedantic -Werror`):**
  - `FoundationInterfaceTests`: পাস (`0 failures`)।
  - `MainControllerTests`: পাস (`0 failures`)।
- **Phase 02 Windows CMake / MSVC বিল্ড:** এই Linux কনটেইনারে MSVC না থাকায় এখনো রান করা হয়নি; GitHub Actions-এ পুশ করে যাচাই করতে হবে।

## জ্ঞাত সীমাবদ্ধতা ও অনুপস্থিত নির্ভরতা

1. এই কনটেইনারে CMake, MSVC (`cl.exe`), এবং Windows SDK নেই।
2. Phase 05-এর আগে যাচাইকৃত Bijoy 52 লেআউট স্পেসিফিকেশন ও এনকোডিং রেফারেন্স প্রয়োজন।
3. Phase 08-এর আগে প্রতিটি ফন্টের পুনর্বিতরণ লাইসেন্স যাচাই করতে হবে।

## পরবর্তী কাজের ধাপ

GitHub Actions-এ Phase 02 বিল্ড ও `MainControllerTests` সফল হলে **Phase 03 — Windows IME Foundation** (TSF COM, `TextService`, `TSFIntegration`, `CompositionManager`, `TextStore`, `EditSession`, `InputMethodRegistration`) শুরু করা হবে।
