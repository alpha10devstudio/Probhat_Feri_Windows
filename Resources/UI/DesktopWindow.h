#pragma once

#include "AppLifecycle.h"
#include "AppViewModel.h"
#include "FloatingBarWindow.h"

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>

#include <memory>
#include <vector>

namespace probhat_feri::ui {

// Native Win32 host for PROBHAT FERI WINDOWS:
// - Starts hidden (no large Main Application Window auto-opened; Section 13.1)
// - Hosts strictly mutually exclusive Floating Bar Mode OR Taskbar Mode (Section 13.4)
// - Opens Settings window strictly on demand; closing Settings keeps service active (Section 13.2)
// - Uses authentic PROBHAT FERI logo icon everywhere (Section 13.6)
// - Performs full shutdown only after user Exit Confirmation (Section 13.5)
class DesktopWindow {
public:
    DesktopWindow(AppViewModel& viewModel, AppLifecycle& lifecycle);
    ~DesktopWindow();

    DesktopWindow(const DesktopWindow&) = delete;
    DesktopWindow& operator=(const DesktopWindow&) = delete;

    [[nodiscard]] bool CreateAndStart(HINSTANCE hInstance);
    [[nodiscard]] int RunMessageLoop();

    void ApplyInterfaceMode(settings::InterfaceMode mode);
    void OpenSettingsWindow();
    void HideSettingsWindow();
    void RequestExitWithConfirmation();

    [[nodiscard]] static UINT GetActivateMessageId() noexcept;

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void CreateResources();
    void ReleaseResources();
    void LoadAppIcons();
    void BuildControls();
    void RefreshAllText();
    void RefreshOverviewPanel();
    void RefreshFontsPanel();
    void RefreshGeneralPanel();
    void RefreshShortcutsPanel();
    void RefreshAboutPanel();
    void RefreshStatusBar();
    void UpdateTabVisibility();

    void HandleCommand(UINT controlId, UINT notifyCode);
    void ShowTrayMenu();
    void AddTrayIcon();
    void RemoveTrayIcon();
    void SyncActiveEngineIndicators();

    HWND AddControl(
        DWORD exStyle,
        const wchar_t* className,
        const wchar_t* text,
        DWORD style,
        int x,
        int y,
        int w,
        int h,
        UINT id,
        HFONT font,
        std::vector<HWND>* tabBucket = nullptr);

    void ApplySelectedShortcut(EngineId engineId, UINT ctrlId, UINT altId, UINT shiftId, UINT keyComboId);
    void PopulateKeyCombo(HWND combo);
    void SyncShortcutControls(
        const HotkeyBinding& binding,
        HWND ctrlCheck,
        HWND altCheck,
        HWND shiftCheck,
        HWND keyCombo,
        HWND currentLabel);
    void UpdateFontPreviewControl();

    AppViewModel& viewModel_;
    AppLifecycle& lifecycle_;
    HINSTANCE hInstance_ = nullptr;
    HWND hwnd_ = nullptr;
    UINT dpi_ = 96;
    bool shuttingDown_ = false;

    HICON appIconLarge_ = nullptr;
    HICON appIconSmall_ = nullptr;
    std::unique_ptr<FloatingBarWindow> floatingBar_;

    // GDI resources
    HFONT uiFont_ = nullptr;
    HFONT uiBoldFont_ = nullptr;
    HFONT titleFont_ = nullptr;
    HFONT previewFont_ = nullptr;
    HBRUSH bgBrush_ = nullptr;
    HBRUSH sidebarBrush_ = nullptr;
    HBRUSH cardBrush_ = nullptr;
    HBRUSH headerBrush_ = nullptr;

    NOTIFYICONDATAW trayData_{};
    bool trayAdded_ = false;

    // Persistent frame controls
    HWND headerTitle_ = nullptr;
    HWND headerSubtitle_ = nullptr;
    HWND activeBadgeLabel_ = nullptr;
    HWND statusLabel_ = nullptr;

    HWND navButtons_[5]{};
    HWND saveButton_ = nullptr;
    HWND reloadButton_ = nullptr;
    HWND resetSectionButton_ = nullptr;
    HWND resetAllButton_ = nullptr;

    // Tab buckets for instant visibility switching
    std::vector<HWND> overviewControls_;
    std::vector<HWND> fontControls_;
    std::vector<HWND> generalControls_;
    std::vector<HWND> shortcutControls_;
    std::vector<HWND> aboutControls_;

    // Overview panel controls
    HWND overviewHeading_ = nullptr;
    HWND cardTitle_[3]{};
    HWND cardShortcut_[3]{};
    HWND cardFont_[3]{};
    HWND cardSwitchBtn_[3]{};
    HWND bijoyModeCaption_ = nullptr;
    HWND bijoyModeCombo_ = nullptr;
    HWND bijoyModeNote_ = nullptr;

    // Fonts panel controls
    HWND fontsHeading_ = nullptr;
    HWND fontEngineCombo_ = nullptr;
    HWND fontFamilyCombo_ = nullptr;
    HWND fontRefreshBtn_ = nullptr;
    HWND fontRestoreBtn_ = nullptr;
    HWND fontPreviewCaption_ = nullptr;
    HWND fontPreviewText_ = nullptr;
    HWND fontLicenseCaption_ = nullptr;
    HWND fontLicenseText_ = nullptr;
    HWND fontScopeNote_ = nullptr;
    EngineId selectedFontEngine_ = EngineId::ProvatFeri;

    // General panel controls
    HWND generalHeading_ = nullptr;
    HWND langCaption_ = nullptr;
    HWND langCombo_ = nullptr;
    HWND interfaceModeCaption_ = nullptr;
    HWND interfaceModeCombo_ = nullptr;
    HWND chkStartup_ = nullptr;
    HWND chkStatusIndicator_ = nullptr;
    HWND chkPreviewBar_ = nullptr;
    HWND chkSound_ = nullptr;
    HWND chkCommitFocus_ = nullptr;
    HWND chkCommitSwitch_ = nullptr;
    HWND defaultEngineCaption_ = nullptr;
    HWND defaultEngineCombo_ = nullptr;
    HWND chkEnableProvat_ = nullptr;
    HWND chkEnableBijoy_ = nullptr;
    HWND chkEnableEnglish_ = nullptr;
    HWND chkEnglishPassThrough_ = nullptr;

    // Shortcuts panel controls
    HWND shortcutsHeading_ = nullptr;
    HWND shortcutTitle_[3]{};
    HWND shortcutCurrent_[3]{};
    HWND shortcutCtrl_[3]{};
    HWND shortcutAlt_[3]{};
    HWND shortcutShift_[3]{};
    HWND shortcutKeyCombo_[3]{};
    HWND shortcutApplyBtn_[3]{};
    HWND shortcutAltGrNote_ = nullptr;
    HWND shortcutConflictNote_ = nullptr;

    // About panel controls
    HWND aboutHeading_ = nullptr;
    HWND aboutProduct_ = nullptr;
    HWND aboutVersion_ = nullptr;
    HWND aboutPlatform_ = nullptr;
    HWND aboutArch_ = nullptr;
    HWND aboutFontPolicy_ = nullptr;
    HWND aboutBijoyNote_ = nullptr;

    bool suppressingEvents_ = false;
};

}  // namespace probhat_feri::ui

#endif  // _WIN32
