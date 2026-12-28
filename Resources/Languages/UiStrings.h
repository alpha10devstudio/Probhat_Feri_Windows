#pragma once

#include <string_view>

namespace probhat_feri::ui {

enum class UiLanguage {
    Bengali,
    English
};

// Bilingual UI string table (bn-BD / en-US). Stored as UTF-8 and converted to
// UTF-16 only at the Win32 boundary so tests remain cleanly cross-platform.
struct UiStrings {
    std::string_view appTitle;
    std::string_view appSubtitle;
    std::string_view activeLayoutLabel;

    // Navigation tabs
    std::string_view navOverview;
    std::string_view navFonts;
    std::string_view navGeneral;
    std::string_view navShortcuts;
    std::string_view navAbout;

    // Action buttons
    std::string_view btnSave;
    std::string_view btnReload;
    std::string_view btnResetSection;
    std::string_view btnResetAll;
    std::string_view btnActivate;
    std::string_view btnActive;
    std::string_view btnDisabled;
    std::string_view btnRefreshFonts;
    std::string_view btnRestoreDefault;
    std::string_view btnApplyShortcut;

    // Section headings & notices
    std::string_view overviewHeading;
    std::string_view bijoyModeLabel;
    std::string_view bijoyModeUnicode;
    std::string_view bijoyModeClassicAnsi;
    std::string_view bijoyAnsiTableNote;

    std::string_view fontsHeading;
    std::string_view fontPreviewLabel;
    std::string_view fontLicenseLabel;
    std::string_view windowsFontScopeNote;
    std::string_view sutonnyLicenseWarning;
    std::string_view nikoshLicenseNote;
    std::string_view fontVerifiedNotBundledNote;

    std::string_view generalHeading;
    std::string_view labelUiLanguage;
    std::string_view labelLaunchOnStartup;
    std::string_view labelInterfaceMode;
    std::string_view modeFloatingBar;
    std::string_view modeTaskbar;
    std::string_view labelShowStatusIndicator;
    std::string_view labelShowPreviewBar;
    std::string_view labelSoundFeedback;
    std::string_view labelCommitOnFocusLoss;
    std::string_view labelCommitOnEngineSwitch;
    std::string_view labelDefaultEngine;
    std::string_view labelEnableProvat;
    std::string_view labelEnableBijoy;
    std::string_view labelEnableEnglish;
    std::string_view labelEnglishPassThrough;

    std::string_view shortcutsHeading;
    std::string_view shortcutsKeyLabel;
    std::string_view shortcutsAltGrNote;
    std::string_view shortcutsNoSilentOverrideNote;

    std::string_view aboutHeading;
    std::string_view aboutVersionLabel;
    std::string_view aboutPlatformLabel;
    std::string_view aboutArchitectureNote;
    std::string_view aboutFontPolicyNote;

    // Tray menu & Floating Bar
    std::string_view trayOpenSettings;
    std::string_view traySwitchToFloating;
    std::string_view traySwitchToTaskbar;
    std::string_view trayExit;
    std::string_view floatingBarTooltip;
    std::string_view exitConfirmTitle;
    std::string_view exitConfirmMessage;

    // Status feedback
    std::string_view statusReady;
    std::string_view statusSaved;
    std::string_view statusLoaded;
    std::string_view statusFontsRefreshed;
    std::string_view statusShortcutApplied;
    std::string_view statusResetDone;
    std::string_view statusLayoutSwitched;
    std::string_view statusCannotSwitchDisabled;
    std::string_view statusAutoStartEnabled;
    std::string_view statusAutoStartDisabled;
    std::string_view statusAutoStartFailed;
    std::string_view statusModeFloating;
    std::string_view statusModeTaskbar;
};

[[nodiscard]] UiLanguage ParseUiLanguage(std::string_view code) noexcept;
[[nodiscard]] const UiStrings& GetUiStrings(UiLanguage language) noexcept;
[[nodiscard]] const UiStrings& GetUiStrings(std::string_view languageCode) noexcept;

}  // namespace probhat_feri::ui
