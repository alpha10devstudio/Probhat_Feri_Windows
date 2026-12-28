# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Phase 01 — Project Foundation (Linux GCC-তে কোড ও ইন্টারফেস টেস্ট সম্পন্ন; Windows MSVC/CMake বিল্ড যাচাই বাকি)**

অনুমোদিত ফোল্ডার কাঠামো, `CMakeLists.txt`, প্রাথমিক JSON কনফিগারেশন, `Shared/` C++20 ইন্টারফেসসমূহ এবং `FoundationInterfaceTests.cpp` তৈরি করা হয়েছে। তিনটি টাইপিং ইঞ্জিনের লজিক এখনো শুরু হয়নি (পরিকল্পনা অনুযায়ী পরবর্তী ফেজসমূহে তৈরি হবে)।

## প্রধান সিদ্ধান্ত ও বর্তমান অবস্থা

1. **Android APK বিল্ড ওয়ার্কফ্লো নিষ্ক্রিয় করা হয়েছে:** `.github/workflows/android-debug-apk.yml` মুছে না ফেলে `.github/workflows/android-debug-apk.yml.disabled` নামে সংরক্ষণ করা হয়েছে।
2. **Android-এর পুরোনো সোর্স কোড সংরক্ষিত আছে:** `app/`, `build.gradle.kts`, `settings.gradle.kts`, `gradle/`, `gradlew`, `gradle.properties`, রিসোর্স, সাইনিং কনফিগারেশন ও টেস্টসমূহ সম্পূর্ণ অক্ষত আছে।
3. **Windows Desktop Application এখন প্রধান উন্নয়ন লক্ষ্য:** C++20, CMake, MSVC এবং Windows TSF (Text Services Framework) ভিত্তিক Native Windows IME তৈরি করা হচ্ছে।
4. **Windows Build ওয়ার্কফ্লো প্রস্তুত:** `.github/workflows/windows-build.yml` (`windows-latest`, MSVC, CMake, C++20, Windows SDK)। এখন `CMakeLists.txt` প্রস্তুত হওয়ায় GitHub-এ পুশ করলে প্রকৃত CMake/MSVC কনফিগার, বিল্ড ও CTest রান হবে।
5. **চূড়ান্ত বিতরণযোগ্য আউটপুট:** প্রথম পর্যায়ে **`PROBHAT-FERI-Setup.exe`** (EXE Installer) এবং পরবর্তী পর্যায়ে **`PROBHAT-FERI.msi`** (MSI Installer)। ঐচ্ছিকভাবে **`PROBHAT-FERI-Portable.zip`**। PDB ফাইল শুধু ডিবাগিংয়ের জন্য।

## ডেভেলপমেন্ট এনভায়রনমেন্ট পর্যবেক্ষণ

পরীক্ষার তারিখ: ২০২৬-১২-২৮

| পরীক্ষা | ফলাফল |
| --- | --- |
| অপারেটিং সিস্টেম | Linux (`x86_64 GNU/Linux`, gVisor kernel) |
| উপলব্ধ C++ কম্পাইলার | `g++ (Debian 12.2.0-14+deb12u1) 12.2.0` |
| CMake | ইনস্টল করা নেই |
| MSVC (`cl.exe`) / Windows SDK / TSF headers | অনুপলব্ধ |
| MinGW ক্রস-কম্পাইলার | অনুপলব্ধ |
| Android রেফারেন্স সোর্স | `app/src/main/java/com/alpha10/probhatferi/`-এ অক্ষত আছে |

## সম্পন্ন কাজসমূহ

### Pre-Phase 01 (ডকুমেন্টেশন ও ওয়ার্কফ্লো)
- `docs/MASTER_PROMPT.md`, `docs/PROJECT_STATUS.md`, `docs/TECHNICAL_ARCHITECTURE.md`, `docs/PROJECT_STRUCTURE.md` সংরক্ষণ ও আপডেট।
- Android APK বিল্ড ওয়ার্কফ্লো `.github/workflows/android-debug-apk.yml.disabled`-এ নিষ্ক্রিয়।
- Windows বিল্ড ওয়ার্কফ্লো `.github/workflows/windows-build.yml` তৈরি।

### Phase 01 — Project Foundation
- অনুমোদিত সম্পূর্ণ ফোল্ডার কাঠামো তৈরি (`.gitkeep` সহ যাতে Git-এ সব ফোল্ডার সংরক্ষিত থাকে):
  - `MainController/`, `Engines/{ProvatFeri,Bijoy52,English}/`, `WindowsIME/`, `FontManager/{ProvatFeriFonts,Bijoy52Fonts,EnglishFonts}/`, `Settings/`, `Resources/`, `Installer/`, `Shared/`, `Configuration/`, `Tests/`
- `CMakeLists.txt` তৈরি (CMake 3.20+, C++20, MSVC `/W4 /permissive- /utf-8 /EHsc`, Windows 10/11 টার্গেট `_WIN32_WINNT=0x0A00`, `UNICODE`/`_UNICODE`, CTest সমর্থন)।
- `Shared/`-এ ৬টি OS-নিরপেক্ষ C++20 ইন্টারফেস হেডার তৈরি:
  - `CommonTypes.h`, `InputEvent.h`, `OutputEvent.h`, `EngineInterface.h`, `FontInterface.h`, `EncodingInterface.h`
- `Configuration/`-এ ৩টি প্রাথমিক কনফিগারেশন ফাইল তৈরি:
  - `EngineConfig.json`, `FontConfig.json`, `HotkeyConfig.json`
- `Tests/IntegrationTests/FoundationInterfaceTests.cpp` তৈরি।
- `README.md` তৈরি।

## অমীমাংসিত/বাকি কাজ (১২-ফেজ রোডম্যাপ)

- [ ] Phase 01 — MSVC/CMake প্রকৃত Windows বিল্ড যাচাই (GitHub Actions `windows-latest` বা Windows কম্পিউটারে)
- [ ] Phase 02 — Main Controller (`Controller`, `EngineManager`, `StateManager`, `InputRouter`, `HotkeyManager`)
- [ ] Phase 03 — Windows IME Foundation (TSF COM, `TextService`, `TextStore`, `EditSession`, `CompositionManager`, রেজিস্ট্রেশন)
- [ ] Phase 04 — PROBHAT FERI Engine (Android সোর্স থেকে পোর্ট করা)
- [ ] Phase 05 — BIJOY 52 Engine (যাচাইকৃত বিজয় ৫২ স্পেসিফিকেশন ও এনকোডিং রেফারেন্স প্রয়োজন)
- [ ] Phase 06 — ENGLISH Engine
- [ ] Phase 07 — Engine Switching ও Hotkeys (`Ctrl+Alt+P`, `Ctrl+Alt+B`, `Ctrl+Alt+E`)
- [ ] Phase 08 — Font Management (লাইসেন্স যাচাই, স্ক্যানার, সিলেক্টর, প্রিফারেন্স)
- [ ] Phase 09 — Settings System
- [ ] Phase 10 — User Interface
- [ ] Phase 11 — Testing ও Optimization
- [ ] Phase 12 — Installer ও Final Release (`PROBHAT-FERI-Setup.exe`, পরবর্তীতে `PROBHAT-FERI.msi`)

## তৈরি বা পরিবর্তিত ফাইলসমূহ (Phase 01)

- তৈরি: `CMakeLists.txt`
- তৈরি: `README.md`
- তৈরি: `Shared/CommonTypes.h`
- তৈরি: `Shared/InputEvent.h`
- তৈরি: `Shared/OutputEvent.h`
- তৈরি: `Shared/EngineInterface.h`
- তৈরি: `Shared/FontInterface.h`
- তৈরি: `Shared/EncodingInterface.h`
- তৈরি: `Configuration/EngineConfig.json`
- তৈরি: `Configuration/FontConfig.json`
- তৈরি: `Configuration/HotkeyConfig.json`
- তৈরি: `Tests/IntegrationTests/FoundationInterfaceTests.cpp`
- তৈরি: অনুমোদিত ফোল্ডার কাঠামোর জন্য খালি ডিরেক্টরি ও `.gitkeep` ফাইলসমূহ
- আপডেট: `docs/PROJECT_STATUS.md`

## বিল্ড ও টেস্ট ফলাফল

- **Linux `g++ 12.2.0` (`-std=c++20 -Wall -Wextra -Wpedantic -Werror`):** `FoundationInterfaceTests.cpp` সফলভাবে কম্পাইল হয়েছে (কোনো warning/error নেই) এবং টেস্ট পাস করেছে (`FoundationInterfaceTests passed (0 failures).`)।
- **JSON কনফিগ যাচাই (`python3 json.load`):** তিনটি কনফিগ ফাইলই বৈধ (`JSON_CONFIGS_VALID`)।
- **Windows GitHub Actions প্রথম রান:** হার্ডকোড করা `-G "Visual Studio 17 2022"` জেনারেটর `windows-latest` রানারে খুঁজে না পাওয়ায় কনফিগার ধাপ ব্যর্থ হয়েছিল (`exit code 1`)।
- **সংশোধন প্রয়োগ করা হয়েছে:** `.github/workflows/windows-build.yml`-এ `ilammy/msvc-dev-cmd@v1`-এর সাথে `Ninja` জেনারেটর (`-DCMAKE_CXX_COMPILER=cl`) এবং ফলব্যাক হিসেবে `vswhere` অটো-ডিটেকশন (`Visual Studio 18 2026` / `17 2022` / `16 2019` / `NMake Makefiles`) যুক্ত করা হয়েছে। পুনরায় GitHub Actions চালিয়ে যাচাই বাকি।

## জ্ঞাত সীমাবদ্ধতা ও অনুপস্থিত নির্ভরতা

1. এই কনটেইনারে CMake, MSVC (`cl.exe`), এবং Windows SDK নেই — তাই `CMakeLists.txt` ও Windows-specific ফ্ল্যাগগুলো প্রকৃত Windows/MSVC পরিবেশে প্রথমবার যাচাই করতে হবে।
2. Phase 05-এর আগে যাচাইকৃত Bijoy 52 লেআউট স্পেসিফিকেশন ও অনুমোদিত এনকোডিং রেফারেন্স প্রয়োজন।
3. Phase 08-এর আগে ফন্টগুলোর (Noto Sans Bengali, Nikosh, Hind Siliguri, SutonnyMJ, Inter, Roboto) পুনর্বিতরণ লাইসেন্স যাচাই করতে হবে।

## পরবর্তী কাজের ধাপ

প্রজেক্ট মালিকের অনুমোদন পেলে **Phase 02 — Main Controller** (`MainController/Controller`, `EngineManager`, `StateManager`, `InputRouter`, `HotkeyManager`) বাস্তবায়ন ও ইউনিট টেস্ট শুরু করা হবে।
