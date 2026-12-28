# PROBHAT-FERI-WINDOWS — অনুমোদিত প্রজেক্ট স্ট্রাকচার

```text
PROBHAT-FERI-WINDOWS/
│
├── MainController/
│   ├── Controller.cpp
│   ├── EngineManager.cpp
│   ├── HotkeyManager.cpp
│   ├── InputRouter.cpp
│   └── StateManager.cpp
│
├── Engines/
│   ├── ProvatFeri/
│   │   ├── ProvatEngine.cpp
│   │   ├── KeyMapping.cpp
│   │   ├── Composer.cpp
│   │   └── ProvatConfig.cpp
│   │
│   ├── Bijoy52/
│   │   ├── BijoyEngine.cpp
│   │   ├── KeyMapping.cpp
│   │   ├── Composer.cpp
│   │   ├── BijoyConfig.cpp
│   │   └── EncodingConverter.cpp
│   │
│   └── English/
│       ├── EnglishEngine.cpp
│       └── EnglishConfig.cpp
│
├── WindowsIME/
│   ├── TextService.cpp
│   ├── TSFIntegration.cpp
│   ├── CompositionManager.cpp
│   ├── TextStore.cpp
│   ├── EditSession.cpp
│   └── InputMethodRegistration.cpp
│
├── FontManager/
│   ├── FontController.cpp
│   ├── FontScanner.cpp
│   ├── FontInstaller.cpp
│   ├── FontUninstaller.cpp
│   ├── FontSelector.cpp
│   ├── FontFallback.cpp
│   │
│   ├── ProvatFeriFonts/
│   │   ├── Nikosh/
│   │   ├── NotoSansBengali/
│   │   └── HindSiliguri/
│   │
│   ├── Bijoy52Fonts/
│   │   └── SutonnyMJ/
│   │
│   └── EnglishFonts/
│       ├── Inter/
│       └── Roboto/
│
├── Settings/
│   ├── SettingsController.cpp
│   ├── GeneralSettings.cpp
│   ├── LayoutSettings.cpp
│   ├── FontSettings.cpp
│   ├── HotkeySettings.cpp
│   └── UserPreferences.cpp
│
├── Resources/
│   ├── Icons/
│   ├── Images/
│   ├── Languages/
│   └── UI/
│
├── Installer/
│   ├── Setup/
│   ├── FontInstallation/
│   ├── FontLicense/
│   ├── IMERegistration/
│   ├── Dependencies/
│   └── Uninstaller/
│
├── Shared/
│   ├── EngineInterface.h
│   ├── InputEvent.h
│   ├── OutputEvent.h
│   ├── FontInterface.h
│   ├── EncodingInterface.h
│   └── CommonTypes.h
│
├── Configuration/
│   ├── EngineConfig.json
│   ├── FontConfig.json
│   └── HotkeyConfig.json
│
├── Tests/
│   ├── ProvatFeriTests/
│   ├── Bijoy52Tests/
│   ├── EnglishTests/
│   ├── FontTests/
│   └── IntegrationTests/
│
├── docs/
│   ├── MASTER_PROMPT.md
│   ├── PROJECT_STATUS.md
│   ├── TECHNICAL_ARCHITECTURE.md
│   └── PROJECT_STRUCTURE.md
│
├── CMakeLists.txt
└── README.md
```

> নোট: প্রজেক্টের বিদ্যমান Android সোর্স কোড (`app/`, `build.gradle.kts`, `settings.gradle.kts`, `gradle/`, `gradlew` ইত্যাদি) এবং ওয়েব প্রিভিউ অ্যাপ (`src/`, `index.html`, `package.json`, `vite.config.ts`) সম্পূর্ণ অক্ষত রেখে সংরক্ষণ করা হয়েছে।
