# PROBHAT FERI WINDOWS — প্রজেক্ট স্ট্যাটাস

## বর্তমান উন্নয়ন পর্যায়

**Pre-Phase 01 — ডকুমেন্টেশন, ওয়ার্কফ্লো ও প্রজেক্ট স্ট্রাকচার প্রস্তুতি**

প্রজেক্ট মালিকের নির্দেশ অনুযায়ী প্রয়োজনীয় ডকুমেন্টেশন, অনুমোদিত ফোল্ডার কাঠামো এবং GitHub Actions ওয়ার্কফ্লো আপডেট করা হয়েছে। এখনো Windows C++ অ্যাপ্লিকেশনের Phase 01 কোড লেখা শুরু হয়নি।

## প্রধান সিদ্ধান্ত ও বর্তমান অবস্থা

1. **Android APK বিল্ড ওয়ার্কফ্লো নিষ্ক্রিয় করা হয়েছে:** `.github/workflows/android-debug-apk.yml` মুছে না ফেলে `.github/workflows/android-debug-apk.yml.disabled` নামে সংরক্ষণ করা হয়েছে।
2. **Android-এর পুরোনো সোর্স কোড সংরক্ষিত আছে:** `app/`, `build.gradle.kts`, `settings.gradle.kts`, `gradle/`, `gradlew`, `gradle.properties`, রিসোর্স, সাইনিং কনফিগারেশন ও টেস্টসমূহ সম্পূর্ণ অক্ষত আছে।
3. **Windows Desktop Application এখন প্রধান উন্নয়ন লক্ষ্য:** C++20, CMake, MSVC এবং Windows TSF (Text Services Framework) ভিত্তিক Native Windows IME তৈরি করা হবে।
4. **Windows Build-এর জন্য নতুন GitHub Actions ওয়ার্কফ্লো প্রস্তুত করা হয়েছে:** `.github/workflows/windows-build.yml` (`windows-latest`, MSVC, CMake, C++20, Windows SDK)। `CMakeLists.txt` প্রস্তুত না হওয়া পর্যন্ত এটি কোনো ভুয়া বিল্ড আউটপুট বা আর্টিফ্যাক্ট তৈরি করবে না।
5. **চূড়ান্ত বিতরণযোগ্য আউটপুট:** প্রথম পর্যায়ে **`PROBHAT-FERI-Setup.exe`** (EXE Installer) এবং পরবর্তী পর্যায়ে **`PROBHAT-FERI.msi`** (MSI Installer)। ঐচ্ছিকভাবে **`PROBHAT-FERI-Portable.zip`** তৈরি করা হতে পারে। ডিবাগ PDB ফাইল সাধারণ ব্যবহারকারীর ইনস্টলারে দেওয়া হবে না।

## ডেভেলপমেন্ট এনভায়রনমেন্ট পর্যবেক্ষণ

পরীক্ষার তারিখ: ২০২৬-১২-২৮

| পরীক্ষা | ফলাফল |
| --- | --- |
| অপারেটিং সিস্টেম | Linux (`x86_64 GNU/Linux`, gVisor kernel) |
| উপলব্ধ C++ কম্পাইলার | `/usr/bin/g++` (শুধু Linux নেটিভ) |
| CMake | ইনস্টল করা নেই |
| MSVC (`cl.exe`) / Windows SDK / TSF headers | অনুপলব্ধ |
| MinGW ক্রস-কম্পাইলার | অনুপলব্ধ |
| Android রেফারেন্স সোর্স | `app/src/main/java/com/alpha10/probhatferi/`-এ অক্ষত আছে |

**বিল্ড সীমাবদ্ধতা:** এই Linux কনটেইনারে সরাসরি Windows MSVC/TSF বাইনারি বা ইনস্টলার কম্পাইল ও টেস্ট করা সম্ভব নয়। Windows বিল্ড ও যাচাইয়ের জন্য GitHub Actions (`windows-latest`) অথবা স্থানীয় Windows/MSVC পরিবেশ ব্যবহার করতে হবে।

## সম্পন্ন কাজসমূহ

- `docs/` ফোল্ডার তৈরি ও ডকুমেন্টেশন সংরক্ষণ।
- `docs/MASTER_PROMPT.md` সংরক্ষণ এবং বাংলায় আপডেট পরিশিষ্ট সংযোজন।
- `docs/PROJECT_STRUCTURE.md`-এ অনুমোদিত `PROBHAT-FERI-WINDOWS/` ফোল্ডার কাঠামো সংরক্ষণ।
- `docs/TECHNICAL_ARCHITECTURE.md` বাংলায় আপডেট।
- `docs/PROJECT_STATUS.md` বাংলায় আপডেট।
- Android APK বিল্ড ওয়ার্কফ্লো `.github/workflows/android-debug-apk.yml.disabled`-এ নিষ্ক্রিয় করা হয়েছে।
- Windows বিল্ড ওয়ার্কফ্লো `.github/workflows/windows-build.yml` তৈরি করা হয়েছে।
- ডেভেলপমেন্ট এনভায়রনমেন্ট ও বিদ্যমান Android রেফারেন্স ফাইলসমূহ পরীক্ষা করা হয়েছে।

## বিদ্যমান Android রেফারেন্স ফাইলসমূহ

অবস্থান: `app/src/main/java/com/alpha10/probhatferi/`

- `layout/`: `ProbhatBanglaLayout.kt`, `EnglishLayout.kt`, `SymbolLayout.kt`, `EmojiCatalog.kt`, `JsonMiniParser.kt`
- `typing/`: `UnicodeComposer.kt`, `WordSuggestionEngine.kt`, `InputConnectionHelper.kt`, `SmartSpaceDotDetector.kt`, `SmartEnterResolver.kt`, `SmartCalculatorEngine.kt`, `CodeContextDetector.kt`, `DictionaryRepository.kt`, `PersonalizedSuggestionRepository.kt`, `StreamingDictionaryParser.kt`, `VoiceSessionGuard.kt`

## অমীমাংসিত/বাকি কাজ (১২-ফেজ রোডম্যাপ)

- [ ] Phase 01 — Project Foundation (`CMakeLists.txt`, `Shared/`, ফোল্ডার কাঠামো)
- [ ] Phase 02 — Main Controller (`Controller`, `EngineManager`, `StateManager`, `InputRouter`)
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

## তৈরি বা পরিবর্তিত ফাইলসমূহ

- রিনেম/নিষ্ক্রিয়: `.github/workflows/android-debug-apk.yml` → `.github/workflows/android-debug-apk.yml.disabled`
- তৈরি: `.github/workflows/windows-build.yml`
- তৈরি: `docs/PROJECT_STRUCTURE.md`
- আপডেট: `docs/MASTER_PROMPT.md`
- আপডেট: `docs/PROJECT_STATUS.md`
- আপডেট: `docs/TECHNICAL_ARCHITECTURE.md`

## বিল্ড ও টেস্ট ফলাফল

- **Windows C++ / CMake / MSVC বিল্ড:** এখনো শুরু হয়নি (Phase 01-এর `CMakeLists.txt` ও সোর্স ফাইল তৈরি হয়নি; এই Linux কনটেইনারে MSVC নেই)।
- **GitHub Actions `windows-build.yml`:** ফাইলটি প্রস্তুত করা হয়েছে, কিন্তু এখনো GitHub-এ চালিয়ে পরীক্ষা করা হয়নি।
- **ওয়েব কম্প্যানিয়ন অ্যাপ:** আগের ধাপে `tsc --noEmit` ও `vite build` সফল হয়েছিল; এই ধাপে ওয়েব সোর্স পরিবর্তন করা হয়নি।

## জ্ঞাত সীমাবদ্ধতা ও অসম্পূর্ণ অংশ

1. `CMakeLists.txt` ও Phase 01-এর C++ ফাইল তৈরি না হওয়ায় Windows EXE/DLL বা ইনস্টলার এখনো বিল্ড হয়নি।
2. এই কনটেইনারে Windows SDK/MSVC না থাকায় নেটিভ Windows TSF বিল্ড ও টেস্ট শুধু `windows-latest` রানার বা Windows কম্পিউটারে করা যাবে।
3. Phase 05-এর আগে যাচাইকৃত Bijoy 52 লেআউট স্পেসিফিকেশন ও অনুমোদিত এনকোডিং রেফারেন্স প্রয়োজন।
4. Phase 08-এর আগে প্রতিটি ফন্টের (Noto Sans Bengali, Nikosh, Hind Siliguri, SutonnyMJ, Inter, Roboto) পুনর্বিতরণ লাইসেন্স যাচাই করতে হবে।

## পরবর্তী কাজের ধাপ

প্রজেক্ট মালিকের বাকি রেফারেন্স বা নির্দেশনা গ্রহণ করে সংরক্ষণ করা। অনুমোদন পেলে **Phase 01 — Project Foundation** (`CMakeLists.txt`, `Shared/` ইন্টারফেস ও মূল ফোল্ডার কাঠামো) শুরু করা হবে।
