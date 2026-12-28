# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Phase 03 — Windows IME Foundation (Linux GCC কোর টেস্ট সম্পন্ন; Windows MSVC/`ProbhatFeriIme.dll` যাচাই বাকি)**

Phase 01 ও Phase 02 প্রজেক্ট মালিকের মাধ্যমে Windows GitHub Actions-এ সফলভাবে যাচাইকৃত হয়েছে। Phase 03-এর সম্পূর্ণ Windows TSF COM স্তর (`TextService`, `TSFIntegration`, `CompositionManager`, `TextStore`, `EditSession`, `InputMethodRegistration`, `ProbhatFeriIme.def`) এবং `WindowsImeCoreTests.cpp` সম্পন্ন হয়েছে।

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

### Phase 03 — Windows IME Foundation (কোড ও GCC কোর টেস্ট সম্পন্ন; Windows DLL বিল্ড যাচাই বাকি)
- `WindowsIME/InputMethodRegistration.{h,cpp}` — PROBHAT FERI-এর নিজস্ব CLSID/Profile GUID, COM `InprocServer32` এবং TSF `ITfInputProcessorProfiles` + `ITfCategoryMgr` রেজিস্ট্রেশন/আনরেজিস্ট্রেশন।
- `WindowsIME/EditSession.{h,cpp}` — `ITfEditSession` COM র‍্যাপার, থ্রেড-সেফ রেফকাউন্টিং ও `EditSession::Request` হেল্পার।
- `WindowsIME/TextStore.{h,cpp}` — `ITfContext` সিলেকশন, টেক্সট ইনসার্ট, কার্সারের আগের টেক্সট রিড/রিপ্লেস, কার্সার পজিশনিং এবং OS-নিরপেক্ষ `ClampCaretOffset`।
- `WindowsIME/CompositionManager.{h,cpp}` — `ITfComposition` লাইফসাইকেল (`StartOrUpdate`, `Commit`, `Cancel`, `OnCompositionTerminated`) এবং OS-নিরপেক্ষ `CompositionState`।
- `WindowsIME/TSFIntegration.{h,cpp}` — `KeySnapshot` → `InputEvent` (AltGr ও আন্তর্জাতিক লেআউট সুরক্ষাসহ), নন-মিউটেটিং `ShouldEatKey`, `MainController::Controller`-এর সাথে সংযোগ ও এডিট-সেশন ডিসপ্যাচ।
- `WindowsIME/TextService.{h,cpp}` — COM `TextService` (`ITfTextInputProcessorEx`, `ITfThreadMgrEventSink`, `ITfKeyEventSink`, `ITfCompositionSink`), `IClassFactory`, `DllMain`, `DllGetClassObject`, `DllCanUnloadNow`, `DllRegisterServer`, `DllUnregisterServer`।
- `WindowsIME/ProbhatFeriIme.def` — COM DLL এক্সপোর্ট তালিকা।
- `CMakeLists.txt`-এ `probhat_feri_ime_core` (STATIC), `WIN32`-এ `probhat_feri_ime` (SHARED → `ProbhatFeriIme.dll`), এবং `windows_ime_core_tests` যুক্ত করা হয়েছে।
- `Tests/IntegrationTests/WindowsImeCoreTests.cpp` তৈরি করা হয়েছে।

## অমীমাংসিত/বাকি কাজ (১২-ফেজ রোডম্যাপ)

- [x] Phase 01 — Project Foundation
- [x] Phase 02 — Main Controller
- [ ] Phase 03 — Windows IME Foundation (GitHub Actions-এ `ProbhatFeriIme.dll` ও `WindowsImeCoreTests` যাচাই বাকি)
- [ ] Phase 04 — PROBHAT FERI Engine (Android সোর্স থেকে পোর্ট করা)
- [ ] Phase 05 — BIJOY 52 Engine (যাচাইকৃত বিজয় ৫২ স্পেসিফিকেশন ও এনকোডিং রেফারেন্স প্রয়োজন)
- [ ] Phase 06 — ENGLISH Engine
- [ ] Phase 07 — Engine Switching ও Hotkeys (`RegisterHotKey` / TSF ইন্টিগ্রেশন)
- [ ] Phase 08 — Font Management (লাইসেন্স যাচাই, স্ক্যানার, সিলেক্টর, প্রিফারেন্স)
- [ ] Phase 09 — Settings System
- [ ] Phase 10 — User Interface
- [ ] Phase 11 — Testing ও Optimization
- [ ] Phase 12 — Installer ও Final Release (`PROBHAT-FERI-Setup.exe`, পরবর্তীতে `PROBHAT-FERI.msi`)

## তৈরি বা পরিবর্তিত ফাইলসমূহ (Phase 03)

- তৈরি: `WindowsIME/InputMethodRegistration.h`, `WindowsIME/InputMethodRegistration.cpp`
- তৈরি: `WindowsIME/EditSession.h`, `WindowsIME/EditSession.cpp`
- তৈরি: `WindowsIME/TextStore.h`, `WindowsIME/TextStore.cpp`
- তৈরি: `WindowsIME/CompositionManager.h`, `WindowsIME/CompositionManager.cpp`
- তৈরি: `WindowsIME/TSFIntegration.h`, `WindowsIME/TSFIntegration.cpp`
- তৈরি: `WindowsIME/TextService.h`, `WindowsIME/TextService.cpp`
- তৈরি: `WindowsIME/ProbhatFeriIme.def`
- তৈরি: `Tests/IntegrationTests/WindowsImeCoreTests.cpp`
- অপসারণ: `WindowsIME/.gitkeep`
- আপডেট: `CMakeLists.txt`
- আপডেট: `docs/PROJECT_STATUS.md`

## বিল্ড ও টেস্ট ফলাফল

- **Phase 01 ও Phase 02 Windows GitHub Actions:** সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন)।
- **Phase 03 Linux `g++ 12.2.0` (`-std=c++20 -Wall -Wextra -Wpedantic -Werror`):**
  - `FoundationInterfaceTests`: পাস (`0 failures`)
  - `MainControllerTests`: পাস (`0 failures`)
  - `WindowsImeCoreTests`: পাস (`0 failures`)
- **Phase 03 Windows `ProbhatFeriIme.dll` (VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0):**
  - `ProbhatFeriIme.dll` প্রথম চেষ্টাতেই কোনো warning/error ছাড়াই সফলভাবে কম্পাইল ও লিংক হয়েছে (`[15/20] Linking CXX shared library ProbhatFeriIme.dll`)।
  - `windows_ime_core_tests.exe`-এ `EditSession::Request` সংক্রান্ত ১টি `LNK2019` লিংক এরর পাওয়া গিয়েছিল; `CMakeLists.txt`-এ `WIN32`-এর অধীনে `WindowsIME/EditSession.cpp`-কে `probhat_feri_ime_core`-এ সরিয়ে সংশোধন করা হয়েছে। পুনরায় GitHub Actions চালিয়ে যাচাই বাকি।

## জ্ঞাত সীমাবদ্ধতা ও অনুপস্থিত নির্ভরতা

1. এই কনটেইনারে Windows SDK ও MSVC নেই — তাই COM/TSF ফাইলগুলো (`EditSession`, `InputMethodRegistration`, `TextService` এবং `TextStore`/`CompositionManager`-এর `#ifdef _WIN32` অংশ) প্রকৃত `windows-latest` রানারে প্রথমবার যাচাই করতে হবে।
2. Notepad/Word/Browser-এ প্রকৃত টাইপিং পরীক্ষা Phase 04–06 (তিনটি ইঞ্জিন) ও Phase 12 (রেজিস্ট্রেশন/ইনস্টলার) ছাড়া সম্ভব নয়।
3. Phase 05-এর আগে যাচাইকৃত Bijoy 52 লেআউট স্পেসিফিকেশন ও এনকোডিং রেফারেন্স প্রয়োজন।
4. Phase 08-এর আগে প্রতিটি ফন্টের পুনর্বিতরণ লাইসেন্স যাচাই করতে হবে।

## পরবর্তী কাজের ধাপ

GitHub Actions-এ Phase 03 (`ProbhatFeriIme.dll` এবং ৩টি CTest স্যুট) সফল হলে **Phase 04 — PROBHAT FERI Engine** (বিদ্যমান Android সোর্স `app/src/main/java/com/alpha10/probhatferi/` গভীরভাবে পড়ে C++20-এ পোর্ট করা) শুরু করা হবে।
