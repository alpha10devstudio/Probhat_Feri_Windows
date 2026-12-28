# PROBHAT FERI WINDOWS — টেকনিক্যাল আর্কিটেকচার

## ১. আর্কিটেকচারের সংক্ষিপ্ত বিবরণ

PROBHAT FERI WINDOWS হলো **C++20**, **CMake**, **MSVC**, এবং Microsoft **Text Services Framework (TSF)** ভিত্তিক একটি মডুলার Native Windows Input Method Editor (IME), যার লক্ষ্য Windows 10 এবং Windows 11।

সিস্টেমটি নিচের স্বাধীন স্তরগুলোতে বিভক্ত:

1. **Windows TSF ইন্টিগ্রেশন স্তর (`WindowsIME/`)** — Windows অ্যাপ্লিকেশনসমূহের সাথে COM TSF সংযোগ।
2. **কেন্দ্রীয় Main Controller (`MainController/`)** — ইঞ্জিন লাইফসাইকেল, একক সক্রিয় ইঞ্জিন নিয়ন্ত্রণ, হটকি এবং ইনপুট রাউটিং।
3. **তিনটি স্বাধীন ইনপুট ইঞ্জিন (`Engines/`)** — সম্পূর্ণ আলাদা স্টেট, কি-ম্যাপিং, কম্পোজিশন বাফার ও এনকোডিং নিয়ম।
4. **ফন্ট ম্যানেজমেন্ট সিস্টেম (`FontManager/`)** — প্রতিটি ইঞ্জিনের জন্য আলাদা ফন্ট তালিকা, Windows ফন্ট স্ক্যানার, ফলব্যাক ও প্রিভিউ সেটিংস।
5. **সেটিংস ও কনফিগারেশন (`Settings/`, `Configuration/`)** — কোর ইঞ্জিন লজিক থেকে আলাদা স্থায়ী ইউজার প্রিফারেন্স।
6. **শেয়ার্ড ইন্টারফেস (`Shared/`)** — মডিউলগুলোর মধ্যে যোগাযোগের জন্য বিশুদ্ধ অ্যাবস্ট্রাক্ট ইন্টারফেস ও কমন ডেটা টাইপ।

```text
Windows অ্যাপ্লিকেশন (Notepad / Word / Browser)
                    │
                    ▼
         WindowsIME/ (TSF COM স্তর)
   TextService • TextStore • EditSession • CompositionManager
                    │
                    ▼
            MainController/
   Controller • EngineManager • StateManager • InputRouter • HotkeyManager
          │            │            │
          ▼            ▼            ▼
   Engines/         Engines/     Engines/
   ProvatFeri/      Bijoy52/     English/
   (Unicode)   (Bijoy+Converter) (QWERTY)
          │            │            │
          └────────────┴────────────┘
                       │
                       ▼
         FontManager/ ও Settings/
```

## ২. তিনটি স্বাধীন ইনপুট ইঞ্জিন

এক সময়ে কেবল **একটি** ইঞ্জিন টেক্সট ইনপুট প্রসেস করতে পারবে। প্রতিটি ইঞ্জিনের নিজস্ব ইন্টারনাল স্টেট ও কম্পোজিশন বাফার থাকবে।

| ইঞ্জিন | প্রদর্শনের নাম | ডিফল্ট শর্টকাট | দায়িত্ব | বিচ্ছিন্নতা |
| --- | --- | --- | --- | --- |
| **ProvatFeri** | প্রভাতফেরী | `Ctrl + Alt + P` | Android PROBHAT FERI কিবোর্ডের কি-ম্যাপিং ও বাংলা ইউনিকোড কম্পোজিশন নিয়ম ফিজিক্যাল কিবোর্ডে পোর্ট করা | `app/src/main/java/com/alpha10/probhatferi/` সোর্স যাচাই করে বাস্তবায়ন |
| **Bijoy52** | বিজয় ৫২ | `Ctrl + Alt + B` | আলাদা বিজয় ৫২-সামঞ্জস্যপূর্ণ কি-ম্যাপিং, কম্পোজিশন এবং এনকোডিং কনভার্টার (লেগ্যাসি ও ইউনিকোড ওয়ার্কফ্লো) | PROBHAT FERI থেকে সম্পূর্ণ আলাদা; যাচাইকৃত স্পেসিফিকেশন ছাড়া তৈরি করা হবে না |
| **English** | English | `Ctrl + Alt + E` | স্ট্যান্ডার্ড QWERTY, বড়/ছোট হাতের অক্ষর এবং সাধারণ পাংচুয়েশন | উভয় বাংলা ইঞ্জিন থেকে সম্পূর্ণ আলাদা |

### নিরাপদ ইঞ্জিন পরিবর্তনের ধাপসমূহ

1. বর্তমান সক্রিয় ইঞ্জিনের অসমাপ্ত কম্পোজিশন নিরাপদভাবে সম্পন্ন (commit) বা বাতিল (cancel) করা।
2. পূর্ববর্তী ইঞ্জিন নিষ্ক্রিয় (deactivate) করা।
3. `StateManager`-এ নতুন ইঞ্জিনকে সক্রিয় হিসেবে চিহ্নিত করা।
4. নতুন ইঞ্জিন সক্রিয় করে পরবর্তী সব ইনপুট কেবল সেখানে রাউট করা।

## ৩. শেয়ার্ড কমিউনিকেশন ইন্টারফেস (`Shared/`)

- `CommonTypes.h` — ইঞ্জিন আইডি, স্ট্যাটাস/এরর কোড ও মডিফায়ার ফ্ল্যাগ।
- `InputEvent.h` — স্বাভাবিককৃত কি-ইভেন্ট (ভার্চুয়াল কি, স্ক্যান কোড, মডিফায়ার, AltGr ও লেআউট তথ্য)।
- `OutputEvent.h` — আউটপুট নির্দেশনা (commit text, composition update, caret/selection range, consume flag)।
- `EngineInterface.h` — তিনটি ইঞ্জিনের কমন ইন্টারফেস (`Initialize`, `Activate`, `Deactivate`, `ProcessKey`, `CommitOrCancelComposition`, `ResetState`, `GetMetadata`)।
- `FontInterface.h` — ফন্ট তথ্য, ইনস্টল করা ফন্ট স্ক্যান ও ইঞ্জিনভিত্তিক ফন্ট সিলেকশন ইন্টারফেস।
- `EncodingInterface.h` — এনকোডিং কনভার্সন ইন্টারফেস (বিজয় ৫২-এর জন্য PROBHAT FERI থেকে আলাদা)।

## ৪. Windows IME ইন্টিগ্রেশন (TSF)

কোনো সাধারণ গ্লোবাল কিবোর্ড হুকের বদলে Microsoft-এর **Text Services Framework (TSF)** ব্যবহার করা হবে:

- `TextService` — COM সার্ভার ও কোর TSF ইন্টারফেসসমূহ।
- `TSFIntegration` — TSF COM অবজেক্ট এবং `MainController`-এর মধ্যে সমন্বয়।
- `EditSession` — `ITfEditSession` ভিত্তিক ডকুমেন্ট রিড/রাইট সেশন।
- `CompositionManager` — `ITfComposition` রেঞ্জ, কম্পোজিশন আপডেট, চূড়ান্তকরণ ও বাতিলকরণ।
- `TextStore` — সাপোর্টেড অ্যাপে আশেপাশের টেক্সট, সিলেকশন ও কার্সার কনটেক্সট পরিচালনা।
- `InputMethodRegistration` — ইনস্টল/আনইনস্টলের সময় COM DLL ও ল্যাঙ্গুয়েজ প্রোফাইল নিবন্ধন ও অপসারণ।

## ৫. হটকি ম্যানেজমেন্ট

চূড়ান্ত ডিফল্ট শর্টকাটসমূহ (অনুমতি ছাড়া পরিবর্তন করা যাবে না):

- `Ctrl + Alt + P` → PROBHAT FERI
- `Ctrl + Alt + B` → BIJOY 52
- `Ctrl + Alt + E` → ENGLISH

`HotkeyManager` কনফ্লিক্ট শনাক্তকরণ, রেজিস্ট্রেশন ব্যর্থতা জানানো, ডুপ্লিকেট রেজিস্ট্রেশন প্রতিরোধ, AltGr আচরণ বিবেচনা এবং `Configuration/HotkeyConfig.json`-এর মাধ্যমে কাস্টমাইজেশন পরিচালনা করবে।

## ৬. ফন্ট ম্যানেজমেন্ট সিস্টেম (`FontManager/`)

প্রতিটি ইঞ্জিনের ফন্ট কনফিগারেশন সম্পূর্ণ আলাদা থাকবে:

- **PROBHAT FERI** — ডিফল্ট: `Noto Sans Bengali`; অতিরিক্ত: `Nikosh`, `Hind Siliguri`
- **BIJOY 52** — ডিফল্ট: `SutonnyMJ` (PROBHAT FERI থেকে সম্পূর্ণ আলাদা)
- **ENGLISH** — ডিফল্ট: `Inter`; অতিরিক্ত: `Roboto`

**গুরুত্বপূর্ণ Windows আচরণ:** একটি IME সাধারণত টেক্সট ইনপুট নিয়ন্ত্রণ করে, লক্ষ্য অ্যাপ্লিকেশনের ডকুমেন্ট ফন্ট জোর করে পরিবর্তন করে না। তাই ফন্ট নির্বাচন মূলত IME প্রিভিউ ও সেটিংস কনফিগারেশন হিসেবে কাজ করবে। কোনো ফন্ট প্যাকেজ করার আগে তার পুনর্বিতরণ লাইসেন্স যাচাই করা বাধ্যতামূলক।

## ৭. বিল্ড পাইপলাইন ও বিতরণযোগ্য আউটপুট

### GitHub Actions ওয়ার্কফ্লো

- **সক্রিয় Windows ওয়ার্কফ্লো:** `.github/workflows/windows-build.yml`
  - রানার: `windows-latest`
  - কম্পাইলার: Microsoft Visual C++ (`MSVC`, x64)
  - বিল্ড সিস্টেম: `CMake`
  - স্ট্যান্ডার্ড: `C++20`
  - Windows SDK: `windows-latest` পরিবেশে থাকা উপযুক্ত Windows SDK
  - নিরাপত্তা নীতি: `CMakeLists.txt` প্রস্তুত না হওয়া পর্যন্ত কোনো ভুয়া বা অসম্পূর্ণ আর্টিফ্যাক্ট আপলোড করা হবে না।
- **নিষ্ক্রিয় Android ওয়ার্কফ্লো:** `.github/workflows/android-debug-apk.yml.disabled` (মুছে না ফেলে ভবিষ্যতের জন্য সংরক্ষিত)।

### চূড়ান্ত Windows আউটপুট ফরম্যাট

| পর্যায় | আউটপুট ফাইল | বিবরণ |
| --- | --- | --- |
| প্রথম পর্যায় | `PROBHAT-FERI-Setup.exe` | প্রধান Windows EXE Installer |
| পরবর্তী পর্যায় | `PROBHAT-FERI.msi` | Windows Installer Package (MSI) |
| মূল উপাদান | EXE ও TSF DLL | মূল অ্যাপ্লিকেশন/সেটিংস EXE, Windows TSF Input Method DLL, কনফিগারেশন, রিসোর্স ও ইনস্টলার/আনইনস্টলার উপাদান |
| ঐচ্ছিক | `PROBHAT-FERI-Portable.zip` | ইনস্টলেশন ছাড়া ব্যবহারের উপযোগী পোর্টেবল প্যাকেজ |
| ডিবাগিং (ডেভেলপার) | `*.pdb` | শুধু ডিবাগিংয়ের জন্য; সাধারণ ব্যবহারকারীর ইনস্টলারে অন্তর্ভুক্ত নয় |

## ৮. অনুমোদিত প্রজেক্ট স্ট্রাকচার

সম্পূর্ণ `PROBHAT-FERI-WINDOWS/` ফোল্ডার কাঠামো `docs/PROJECT_STRUCTURE.md` ফাইলে সংরক্ষণ করা হয়েছে। বিদ্যমান Android সোর্স কোড (`app/` ইত্যাদি) এবং ওয়েব কম্প্যানিয়ন অ্যাপ (`src/` ইত্যাদি) অক্ষত রেখে আলাদাভাবে সংরক্ষিত রয়েছে।
