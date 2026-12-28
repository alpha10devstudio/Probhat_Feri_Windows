# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Phase 08 — Font Management (কোড ও Linux GCC টেস্ট সম্পন্ন; Windows GitHub Actions যাচাই বাকি)**

Phase 01–07 প্রজেক্ট মালিকের মাধ্যমে Windows GitHub Actions-এ সফলভাবে যাচাইকৃত হয়েছে (VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)। Phase 08-এ তিনটি ইঞ্জিনের জন্য সম্পূর্ণ স্বাধীন ফন্ট কালেকশন, Win32 GDI ফন্ট স্ক্যানার, ফলব্যাক রিজলভার, লাইসেন্স-নিয়ন্ত্রিত ফন্ট ইনস্টলার/আনইনস্টলার, এবং সৎ লাইসেন্স ইনভেন্টরি যুক্ত করা হয়েছে।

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

### Phase 08 — Font Management (কোড ও GCC টেস্ট সম্পন্ন; Windows যাচাই বাকি)
- `FontManager/FontScanner.{h,cpp}` — Windows GDI `EnumFontFamiliesExW` স্ক্যানার (`#ifdef _WIN32`), কেস-ইনসেন্সিটিভ ডি-ডুপ্লিকেশন ও যাচাইকৃত/অযাচাইকৃত ফন্ট লাইসেন্স ক্যাটালগ।
- `FontManager/FontSelector.{h,cpp}` — তিনটি ইঞ্জিনের জন্য সম্পূর্ণ আলাদা প্রিফারেন্স ও ডিফল্ট ফন্ট (`PROBHAT FERI`: `Noto Sans Bengali`, `BIJOY 52`: `SutonnyMJ`, `ENGLISH`: `Inter`)।
- `FontManager/FontFallback.{h,cpp}` — অগ্রাধিকারভিত্তিক প্রিভিউ ফন্ট ফলব্যাক রেজল্যুশন (`selected` → `default` → `fallbackFamilies` → ডিফল্ট নাম)।
- `FontManager/FontInstaller.{h,cpp}` — লাইসেন্স-গার্ড (`VerifiedRedistributable` অনুমোদিত; `SutonnyMJ` (`Restricted`) ব্লকড; অযাচাইকৃত `Nikosh` নীরবে বান্ডেল হয় না), ডুপ্লিকেট প্রতিরোধ, এবং Win32 `AddFontResourceExW` + `SendMessageTimeoutW(WM_FONTCHANGE)`।
- `FontManager/FontUninstaller.{h,cpp}` — কেবল `FontInstaller`-এ ট্র্যাক করা ফন্টই সরানো যাবে (`RemoveFontResourceExW`); Windows সিস্টেম ফন্ট বা পূর্ব-ইনস্টল করা ইউজার ফন্ট কখনো স্পর্শ করে না।
- `FontManager/FontController.{h,cpp}` — `IFontManager` বাস্তবায়ন এবং `PROBHAT FERI` ও `BIJOY 52` ফন্ট কালেকশনকে আলাদা রাখা (`SutonnyMJ` কখনো `PROBHAT FERI` তালিকায় লিক হয় না)।
- `Installer/FontLicense/FONT_LICENSES.md` ও আপডেটকৃত `Configuration/FontConfig.json` — সৎ লাইসেন্স তালিকা (কোনো `.ttf`/`.otf` বাইনারি এখনো রিপোজিটরিতে বান্ডেল করা হয়নি)।
- `Tests/FontTests/FontManagerTests.cpp` এবং `CMakeLists.txt`-এ `probhat_feri_font_manager` ও `font_manager_tests` যুক্ত।

## অমীমাংসিত/বাকি কাজ (১২-ফেজ রোডম্যাপ)

- [x] Phase 01 — Project Foundation
- [x] Phase 02 — Main Controller
- [x] Phase 03 — Windows IME Foundation
- [x] Phase 04 — PROBHAT FERI Engine
- [x] Phase 05 — BIJOY 52 Engine (ইউনিকোড মোড যাচাইকৃত; ClassicAnsi বাইট টেবিল ঐচ্ছিকভাবে পরে লোডযোগ্য)
- [x] Phase 06 — ENGLISH Engine
- [x] Phase 07 — Engine Switching ও Hotkeys
- [ ] Phase 08 — Font Management (GitHub Actions-এ MSVC/`probhat_feri_font_manager` ও ৮টি CTest যাচাই বাকি)
- [ ] Phase 09 — Settings System
- [ ] Phase 10 — User Interface
- [ ] Phase 11 — Testing ও Optimization
- [ ] Phase 12 — Installer ও Final Release (`PROBHAT-FERI-Setup.exe`, পরবর্তীতে `PROBHAT-FERI.msi`)

## তৈরি বা পরিবর্তিত ফাইলসমূহ (Phase 08)

- তৈরি: `FontManager/FontScanner.{h,cpp}`, `FontManager/FontFallback.{h,cpp}`, `FontManager/FontSelector.{h,cpp}`
- তৈরি: `FontManager/FontInstaller.{h,cpp}`, `FontManager/FontUninstaller.{h,cpp}`, `FontManager/FontController.{h,cpp}`
- তৈরি: `Installer/FontLicense/FONT_LICENSES.md`
- তৈরি: `Tests/FontTests/FontManagerTests.cpp` (এবং `Tests/FontTests/.gitkeep` অপসারিত)
- আপডেট: `Configuration/FontConfig.json`, `CMakeLists.txt`, `docs/PROJECT_STATUS.md`

## ফন্ট লাইসেন্সিং সারসংক্ষেপ (সৎ অবস্থা)

| ফন্ট | কালেকশন | লাইসেন্স ও অবস্থা | বাইনারি বান্ডেল? |
|---|---|---|---|
| `Noto Sans Bengali` | `PROBHAT FERI` | SIL OFL 1.1 (`VerifiedRedistributable`) | না |
| `Hind Siliguri` | `PROBHAT FERI` | SIL OFL 1.1 (`VerifiedRedistributable`) | না |
| `Inter` | `ENGLISH` | SIL OFL 1.1 (`VerifiedRedistributable`) | না |
| `Roboto` | `ENGLISH` | Apache 2.0 (`VerifiedRedistributable`) | না |
| `Nikosh` | `PROBHAT FERI` | অযাচাইকৃত (`Unknown`) — বান্ডেল করার আগে যাচাই আবশ্যক | না |
| `SutonnyMJ` | `BIJOY 52` | প্রোপ্রাইটারি (`Restricted`) — লিখিত অনুমতি ছাড়া বান্ডেল নিষিদ্ধ | না |

## বিল্ড ও টেস্ট ফলাফল

- **Phase 01–07 Windows GitHub Actions:** সফল (প্রজেক্ট মালিক নিশ্চিত করেছেন; VS 18 / MSVC 14.52 / Windows SDK 10.0.26100.0)।
- **Phase 08 JSON যাচাই:** `EngineConfig.json`, `FontConfig.json`, `HotkeyConfig.json` বৈধ।
- **Phase 08 Linux `g++ 12.2.0` (`-std=c++20 -Wall -Wextra -Wpedantic -Werror`):**
  - `FoundationInterfaceTests`: পাস (`0 failures`)
  - `MainControllerTests`: পাস (`0 failures`)
  - `WindowsImeCoreTests`: পাস (`0 failures`)
  - `ProvatFeriEngineTests`: পাস (`0 failures`)
  - `Bijoy52EngineTests`: পাস (`0 failures`)
  - `EnglishEngineTests`: পাস (`0 failures`)
  - `EngineSwitchingTests`: পাস (`0 failures`)
  - `FontManagerTests`: পাস (`0 failures`)
- **Phase 08 Windows GitHub Actions (`probhat_feri_font_manager` + ৮টি `CTest`):** যাচাই বাকি।

## জ্ঞাত সীমাবদ্ধতা ও অনুপস্থিত নির্ভরতা

1. এই কনটেইনারে Windows SDK ও MSVC নেই — `FontScanner.cpp`, `FontInstaller.cpp`, ও `FontUninstaller.cpp`-এর GDI অংশ (`EnumFontFamiliesExW`, `AddFontResourceExW`, `RemoveFontResourceExW`, `SendMessageTimeoutW`) GitHub Actions (`windows-latest`) রানারে যাচাই করতে হবে।
2. রিপোজিটরিতে এখনো কোনো `.ttf`/`.otf`/`.ttc` ফন্ট বাইনারি যুক্ত করা হয়নি; `SutonnyMJ` অনুমতি ছাড়া বান্ডেল করা যাবে না এবং `Nikosh`-এর পুনর্বিতরণ লাইসেন্স যাচাই বাকি।
3. সংযুক্ত PDF-এ **SutonnyMJ CP1252 লিগ্যাসি ANSI বাইট-ম্যাপিং টেবিল** নেই; `ClassicAnsi` মোড ব্যবহারের জন্য যাচাইকৃত টেবিল (`LoadMappingTable`) ঐচ্ছিকভাবে পরে সরবরাহ করতে হবে।
4. Windows-এ IME কেবল টেক্সট ইনপুট ও নিজের UI প্রিভিউ ফন্ট নিয়ন্ত্রণ করে; অন্য অ্যাপের (Notepad/Word/Browser) ডকুমেন্ট ফন্ট জোর করে পরিবর্তন করে না।

## পরবর্তী কাজের ধাপ

GitHub Actions-এ Phase 08 (`probhat_feri_font_manager` এবং ৮টি CTest স্যুট) সফল হলে **Phase 09 — Settings System** শুরু করা হবে।
