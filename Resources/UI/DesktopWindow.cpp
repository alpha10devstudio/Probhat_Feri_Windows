#include "DesktopWindow.h"

#ifdef _WIN32

#include "ResourceIds.h"

#include <commctrl.h>

#include <algorithm>
#include <string>
#include <string_view>

namespace probhat_feri::ui {

namespace {

constexpr wchar_t kWindowClassName[] = L"ProbhatFeriDesktopWindowClass";
constexpr wchar_t kActivateMessageName[] = L"ProbhatFeriActivateInstanceMsg";
constexpr UINT kTrayCallbackMsg = WM_APP + 101;
constexpr UINT kTrayIconId = 1;

// Control IDs
enum ControlId : UINT {
    ID_NAV_OVERVIEW = 1001,
    ID_NAV_FONTS = 1002,
    ID_NAV_GENERAL = 1003,
    ID_NAV_SHORTCUTS = 1004,
    ID_NAV_ABOUT = 1005,

    ID_BTN_SAVE = 1010,
    ID_BTN_RELOAD = 1011,
    ID_BTN_RESET_SECTION = 1012,
    ID_BTN_RESET_ALL = 1013,

    ID_OV_SWITCH_PROVAT = 1101,
    ID_OV_SWITCH_BIJOY = 1102,
    ID_OV_SWITCH_ENGLISH = 1103,
    ID_OV_BIJOY_MODE_COMBO = 1110,

    ID_FONT_ENGINE_COMBO = 1201,
    ID_FONT_FAMILY_COMBO = 1202,
    ID_FONT_REFRESH_BTN = 1203,
    ID_FONT_RESTORE_BTN = 1204,

    ID_GEN_LANG_COMBO = 1301,
    ID_GEN_STARTUP_CHK = 1302,
    ID_GEN_STATUS_CHK = 1303,
    ID_GEN_PREVIEW_CHK = 1304,
    ID_GEN_SOUND_CHK = 1305,
    ID_GEN_COMMIT_FOCUS_CHK = 1306,
    ID_GEN_COMMIT_SWITCH_CHK = 1307,
    ID_GEN_DEFAULT_ENGINE_COMBO = 1308,
    ID_GEN_ENABLE_PROVAT_CHK = 1309,
    ID_GEN_ENABLE_BIJOY_CHK = 1310,
    ID_GEN_ENABLE_ENGLISH_CHK = 1311,
    ID_GEN_ENGLISH_PASSTHROUGH_CHK = 1312,
    ID_GEN_INTERFACE_MODE_COMBO = 1313,

    ID_HK_CTRL_0 = 1400,
    ID_HK_ALT_0 = 1401,
    ID_HK_SHIFT_0 = 1402,
    ID_HK_KEY_0 = 1403,
    ID_HK_APPLY_0 = 1404,

    ID_HK_CTRL_1 = 1410,
    ID_HK_ALT_1 = 1411,
    ID_HK_SHIFT_1 = 1412,
    ID_HK_KEY_1 = 1413,
    ID_HK_APPLY_1 = 1414,

    ID_HK_CTRL_2 = 1420,
    ID_HK_ALT_2 = 1421,
    ID_HK_SHIFT_2 = 1422,
    ID_HK_KEY_2 = 1423,
    ID_HK_APPLY_2 = 1424,

    ID_TRAY_PROVAT = 1501,
    ID_TRAY_BIJOY = 1502,
    ID_TRAY_ENGLISH = 1503,
    ID_TRAY_FLOATING_MODE = 1504,
    ID_TRAY_OPEN = 1505,
    ID_TRAY_EXIT = 1506
};

constexpr EngineId kEngineOrder[3] = {
    EngineId::ProvatFeri,
    EngineId::Bijoy52,
    EngineId::English
};

constexpr COLORREF kColorBg = RGB(246, 248, 251);
constexpr COLORREF kColorSidebar = RGB(236, 241, 248);
constexpr COLORREF kColorCard = RGB(255, 255, 255);
constexpr COLORREF kColorHeader = RGB(16, 62, 112);

[[nodiscard]] std::wstring Utf8ToWide(std::string_view utf8) {
    if (utf8.empty()) {
        return {};
    }
    const int needed = MultiByteToWideChar(
        CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (needed <= 0) {
        return {};
    }
    std::wstring out(static_cast<std::size_t>(needed), L'\0');
    MultiByteToWideChar(
        CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), out.data(), needed);
    return out;
}

[[nodiscard]] std::wstring Utf16ToWide(std::u16string_view u16) {
    std::wstring out;
    out.reserve(u16.size());
    for (char16_t ch : u16) {
        out.push_back(static_cast<wchar_t>(ch));
    }
    return out;
}

[[nodiscard]] std::string WideToUtf8(const std::wstring& wide) {
    if (wide.empty()) {
        return {};
    }
    const int needed = WideCharToMultiByte(
        CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) {
        return {};
    }
    std::string out(static_cast<std::size_t>(needed), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), out.data(), needed, nullptr, nullptr);
    return out;
}

[[nodiscard]] int ScaleDpi(int px, UINT dpi) noexcept {
    return MulDiv(px, static_cast<int>(dpi), 96);
}

void SetTextUtf8(HWND hwnd, std::string_view text) {
    if (hwnd != nullptr) {
        SetWindowTextW(hwnd, Utf8ToWide(text).c_str());
    }
}

[[nodiscard]] std::string GetComboSelectedText(HWND combo) {
    const LRESULT sel = SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (sel == CB_ERR) {
        return {};
    }
    const LRESULT len = SendMessageW(combo, CB_GETLBTEXTLEN, static_cast<WPARAM>(sel), 0);
    if (len <= 0) {
        return {};
    }
    std::wstring buf(static_cast<std::size_t>(len) + 1, L'\0');
    SendMessageW(combo, CB_GETLBTEXT, static_cast<WPARAM>(sel),
                 reinterpret_cast<LPARAM>(buf.data()));
    buf.resize(static_cast<std::size_t>(len));
    return WideToUtf8(buf);
}

[[nodiscard]] bool IsChecked(HWND checkbox) noexcept {
    return SendMessageW(checkbox, BM_GETCHECK, 0, 0) == BST_CHECKED;
}

void SetChecked(HWND checkbox, bool checked) noexcept {
    SendMessageW(checkbox, BM_SETCHECK, checked ? BST_CHECKED : BST_UNCHECKED, 0);
}

[[nodiscard]] HFONT MakeFont(const wchar_t* face, int ptSize, int weight, UINT dpi) {
    return CreateFontW(
        -MulDiv(ptSize, static_cast<int>(dpi), 72),
        0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, face);
}

}  // namespace

DesktopWindow::DesktopWindow(AppViewModel& viewModel, AppLifecycle& lifecycle)
    : viewModel_(viewModel), lifecycle_(lifecycle) {}

DesktopWindow::~DesktopWindow() {
    if (floatingBar_) {
        floatingBar_->Destroy();
        floatingBar_.reset();
    }
    RemoveTrayIcon();
    ReleaseResources();
}

UINT DesktopWindow::GetActivateMessageId() noexcept {
    static const UINT msgId = RegisterWindowMessageW(kActivateMessageName);
    return msgId;
}

void DesktopWindow::LoadAppIcons() {
    appIconLarge_ = static_cast<HICON>(LoadImageW(
        hInstance_,
        MAKEINTRESOURCEW(IDI_PROBHAT_FERI_ICON),
        IMAGE_ICON,
        GetSystemMetrics(SM_CXICON),
        GetSystemMetrics(SM_CYICON),
        LR_DEFAULTCOLOR));
    appIconSmall_ = static_cast<HICON>(LoadImageW(
        hInstance_,
        MAKEINTRESOURCEW(IDI_PROBHAT_FERI_ICON),
        IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON),
        GetSystemMetrics(SM_CYSMICON),
        LR_DEFAULTCOLOR));

    if (appIconLarge_ == nullptr) {
        appIconLarge_ = LoadIconW(nullptr, IDI_APPLICATION);
    }
    if (appIconSmall_ == nullptr) {
        appIconSmall_ = appIconLarge_;
    }
}

bool DesktopWindow::CreateAndStart(HINSTANCE hInstance) {
    hInstance_ = hInstance;
    LoadAppIcons();

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = DesktopWindow::WindowProc;
    wc.hInstance = hInstance_;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = appIconLarge_;
    wc.hIconSm = appIconSmall_;
    wc.hbrBackground = CreateSolidBrush(kColorBg);
    wc.lpszClassName = kWindowClassName;
    bgBrush_ = wc.hbrBackground;

    if (RegisterClassExW(&wc) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    const DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    RECT rc{0, 0, 840, 610};
    AdjustWindowRect(&rc, style, FALSE);

    hwnd_ = CreateWindowExW(
        0,
        kWindowClassName,
        L"PROBHAT FERI — Settings",
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        rc.right - rc.left,
        rc.bottom - rc.top,
        nullptr,
        nullptr,
        hInstance_,
        this);

    if (hwnd_ == nullptr) {
        return false;
    }

    // Create the single Floating Bar instance (kept hidden until FloatingBar mode is applied).
    FloatingBarWindow::Callbacks fbCallbacks;
    fbCallbacks.onSwitchEngine = [this](EngineId engineId) {
        (void)viewModel_.SwitchLayout(engineId);
        SyncActiveEngineIndicators();
        RefreshOverviewPanel();
        RefreshStatusBar();
    };
    fbCallbacks.onOpenSettings = [this]() {
        OpenSettingsWindow();
    };
    fbCallbacks.onSwitchToTaskbar = [this]() {
        (void)lifecycle_.SetInterfaceMode(settings::InterfaceMode::Taskbar, true);
        RefreshGeneralPanel();
        RefreshStatusBar();
    };
    fbCallbacks.onRequestExit = [this]() {
        RequestExitWithConfirmation();
    };
    fbCallbacks.onPositionChanged = [this](int x, int y) {
        (void)viewModel_.SetFloatingBarPosition(x, y);
        (void)viewModel_.SavePreferences();
    };

    floatingBar_ = std::make_unique<FloatingBarWindow>(std::move(fbCallbacks));
    const auto& gen = viewModel_.GetSettings().GetGeneral();
    if (!floatingBar_->Create(hInstance_, appIconSmall_, gen.floatingBarX, gen.floatingBarY)) {
        return false;
    }
    floatingBar_->SetTooltipText(Utf8ToWide(viewModel_.GetStrings().floatingBarTooltip).c_str());
    SyncActiveEngineIndicators();

    // Section 13.1: Do NOT show the big Main/Settings window on startup.
    ShowWindow(hwnd_, SW_HIDE);
    ApplyInterfaceMode(lifecycle_.GetActiveInterfaceMode());
    return true;
}

void DesktopWindow::ApplyInterfaceMode(settings::InterfaceMode mode) {
    // Strictly mutually exclusive: Floating Bar OR Taskbar logo icon, never both at once.
    if (mode == settings::InterfaceMode::Taskbar) {
        if (floatingBar_) {
            floatingBar_->SetVisible(false);
        }
        AddTrayIcon();
    } else {
        RemoveTrayIcon();
        if (floatingBar_) {
            floatingBar_->SetActiveEngine(viewModel_.GetActiveEngineId());
            floatingBar_->SetVisible(true);
        }
    }
}

void DesktopWindow::OpenSettingsWindow() {
    if (hwnd_ == nullptr) {
        return;
    }
    RefreshAllText();
    ShowWindow(hwnd_, SW_SHOW);
    ShowWindow(hwnd_, SW_RESTORE);
    SetForegroundWindow(hwnd_);
    lifecycle_.SetSettingsWindowOpen(true);
}

void DesktopWindow::HideSettingsWindow() {
    if (hwnd_ != nullptr) {
        ShowWindow(hwnd_, SW_HIDE);
    }
    // Section 13.2: Closing Settings keeps active Floating Bar / Taskbar Mode & controller running.
    lifecycle_.SetSettingsWindowOpen(false);
}

void DesktopWindow::RequestExitWithConfirmation() {
    if (shuttingDown_) {
        return;
    }
    const auto& s = viewModel_.GetStrings();
    const int choice = MessageBoxW(
        hwnd_,
        Utf8ToWide(s.exitConfirmMessage).c_str(),
        Utf8ToWide(s.exitConfirmTitle).c_str(),
        MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2 | MB_SETFOREGROUND);
    if (choice != IDYES) {
        return;
    }

    shuttingDown_ = true;
    lifecycle_.Shutdown(true);
    if (floatingBar_) {
        floatingBar_->Destroy();
        floatingBar_.reset();
    }
    RemoveTrayIcon();
    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
    }
}

void DesktopWindow::SyncActiveEngineIndicators() {
    if (floatingBar_) {
        floatingBar_->SetActiveEngine(viewModel_.GetActiveEngineId());
    }
}

int DesktopWindow::RunMessageLoop() {
    MSG msg{};
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        if (hwnd_ != nullptr && IsWindowVisible(hwnd_) && IsDialogMessageW(hwnd_, &msg)) {
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return static_cast<int>(msg.wParam);
}

LRESULT CALLBACK DesktopWindow::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    DesktopWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        const auto* cs = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        self = static_cast<DesktopWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        if (self != nullptr) {
            self->hwnd_ = hwnd;
        }
    } else {
        self = reinterpret_cast<DesktopWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }

    if (self != nullptr) {
        return self->HandleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT DesktopWindow::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            dpi_ = GetDpiForWindow(hwnd_);
            if (dpi_ == 0) {
                dpi_ = 96;
            }
            CreateResources();
            BuildControls();
            RefreshAllText();
            UpdateTabVisibility();
            // Tray icon is intentionally NOT added unconditionally here; ApplyInterfaceMode enforces mutual exclusion.
            return 0;

        case WM_COMMAND:
            HandleCommand(LOWORD(wParam), HIWORD(wParam));
            return 0;

        case WM_CLOSE:
            if (!shuttingDown_) {
                HideSettingsWindow();
                return 0;
            }
            DestroyWindow(hwnd_);
            return 0;

        case WM_CTLCOLORSTATIC: {
            HDC hdc = reinterpret_cast<HDC>(wParam);
            HWND target = reinterpret_cast<HWND>(lParam);
            SetBkMode(hdc, TRANSPARENT);
            if (target == headerTitle_ || target == headerSubtitle_ || target == activeBadgeLabel_) {
                SetTextColor(hdc, RGB(255, 255, 255));
                return reinterpret_cast<LRESULT>(headerBrush_);
            }
            if (target == fontPreviewText_) {
                SetTextColor(hdc, RGB(20, 35, 60));
                return reinterpret_cast<LRESULT>(cardBrush_);
            }
            SetTextColor(hdc, RGB(30, 41, 59));
            return reinterpret_cast<LRESULT>(bgBrush_);
        }

        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd_, &ps);
            RECT client{};
            GetClientRect(hwnd_, &client);

            RECT headerRect{0, 0, client.right, ScaleDpi(74, dpi_)};
            FillRect(hdc, &headerRect, headerBrush_);

            RECT sidebarRect{0, ScaleDpi(74, dpi_), ScaleDpi(176, dpi_), client.bottom - ScaleDpi(54, dpi_)};
            FillRect(hdc, &sidebarRect, sidebarBrush_);

            RECT footerRect{0, client.bottom - ScaleDpi(54, dpi_), client.right, client.bottom};
            FillRect(hdc, &footerRect, sidebarBrush_);

            EndPaint(hwnd_, &ps);
            return 0;
        }

        case kTrayCallbackMsg:
            // Section 13.6 #4: clicking Taskbar logo icon opens the popup menu.
            if (lParam == WM_LBUTTONUP || lParam == WM_RBUTTONUP || lParam == WM_CONTEXTMENU) {
                ShowTrayMenu();
            } else if (lParam == WM_LBUTTONDBLCLK) {
                OpenSettingsWindow();
            }
            return 0;

        case WM_DESTROY:
            if (floatingBar_) {
                floatingBar_->Destroy();
                floatingBar_.reset();
            }
            RemoveTrayIcon();
            ReleaseResources();
            PostQuitMessage(0);
            return 0;

        default:
            if (msg == GetActivateMessageId()) {
                if (lifecycle_.GetActiveInterfaceMode() == settings::InterfaceMode::FloatingBar && floatingBar_) {
                    floatingBar_->SetVisible(true);
                    floatingBar_->BringToTopNoActivate();
                } else {
                    ShowTrayMenu();
                }
                return 0;
            }
            return DefWindowProcW(hwnd_, msg, wParam, lParam);
    }
}

void DesktopWindow::CreateResources() {
    uiFont_ = MakeFont(L"Segoe UI", 9, FW_NORMAL, dpi_);
    uiBoldFont_ = MakeFont(L"Segoe UI", 10, FW_SEMIBOLD, dpi_);
    titleFont_ = MakeFont(L"Segoe UI", 15, FW_BOLD, dpi_);
    previewFont_ = MakeFont(L"Nirmala UI", 14, FW_NORMAL, dpi_);

    sidebarBrush_ = CreateSolidBrush(kColorSidebar);
    cardBrush_ = CreateSolidBrush(kColorCard);
    headerBrush_ = CreateSolidBrush(kColorHeader);
}

void DesktopWindow::ReleaseResources() {
    auto deleteObj = [](auto& handle) {
        if (handle != nullptr) {
            DeleteObject(handle);
            handle = nullptr;
        }
    };
    deleteObj(uiFont_);
    deleteObj(uiBoldFont_);
    deleteObj(titleFont_);
    deleteObj(previewFont_);
    deleteObj(sidebarBrush_);
    deleteObj(cardBrush_);
    deleteObj(headerBrush_);
    deleteObj(bgBrush_);
}

HWND DesktopWindow::AddControl(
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
    std::vector<HWND>* tabBucket) {
    HWND ctrl = CreateWindowExW(
        exStyle,
        className,
        text,
        WS_CHILD | WS_VISIBLE | style,
        ScaleDpi(x, dpi_),
        ScaleDpi(y, dpi_),
        ScaleDpi(w, dpi_),
        ScaleDpi(h, dpi_),
        hwnd_,
        reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
        hInstance_,
        nullptr);
    if (ctrl != nullptr && font != nullptr) {
        SendMessageW(ctrl, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    }
    if (tabBucket != nullptr && ctrl != nullptr) {
        tabBucket->push_back(ctrl);
    }
    return ctrl;
}

void DesktopWindow::BuildControls() {
    // Header
    headerTitle_ = AddControl(0, L"STATIC", L"", SS_LEFT, 20, 12, 380, 28, 0, titleFont_);
    headerSubtitle_ = AddControl(0, L"STATIC", L"", SS_LEFT, 20, 42, 420, 20, 0, uiFont_);
    activeBadgeLabel_ = AddControl(0, L"STATIC", L"", SS_RIGHT, 520, 24, 290, 24, 0, uiBoldFont_);

    // Sidebar navigation buttons
    const UINT navIds[5] = {
        ID_NAV_OVERVIEW, ID_NAV_FONTS, ID_NAV_GENERAL, ID_NAV_SHORTCUTS, ID_NAV_ABOUT
    };
    for (int i = 0; i < 5; ++i) {
        navButtons_[i] = AddControl(
            0, L"BUTTON", L"", BS_PUSHBUTTON, 14, 92 + i * 44, 148, 36, navIds[i], uiBoldFont_);
    }

    // Footer action bar
    statusLabel_ = AddControl(0, L"STATIC", L"", SS_LEFT | SS_ENDELLIPSIS, 16, 568, 390, 24, 0, uiFont_);
    saveButton_ = AddControl(0, L"BUTTON", L"", BS_DEFPUSHBUTTON, 420, 562, 92, 32, ID_BTN_SAVE, uiBoldFont_);
    reloadButton_ = AddControl(0, L"BUTTON", L"", BS_PUSHBUTTON, 520, 562, 92, 32, ID_BTN_RELOAD, uiFont_);
    resetSectionButton_ = AddControl(0, L"BUTTON", L"", BS_PUSHBUTTON, 620, 562, 102, 32, ID_BTN_RESET_SECTION, uiFont_);
    resetAllButton_ = AddControl(0, L"BUTTON", L"", BS_PUSHBUTTON, 730, 562, 92, 32, ID_BTN_RESET_ALL, uiFont_);

    // --- Overview panel ---
    overviewHeading_ = AddControl(0, L"STATIC", L"", SS_LEFT, 198, 92, 600, 26, 0, uiBoldFont_, &overviewControls_);
    const UINT switchIds[3] = {ID_OV_SWITCH_PROVAT, ID_OV_SWITCH_BIJOY, ID_OV_SWITCH_ENGLISH};
    for (int i = 0; i < 3; ++i) {
        const int y = 132 + i * 96;
        cardTitle_[i] = AddControl(0, L"STATIC", L"", SS_LEFT, 210, y, 360, 24, 0, uiBoldFont_, &overviewControls_);
        cardShortcut_[i] = AddControl(0, L"STATIC", L"", SS_LEFT, 210, y + 26, 360, 20, 0, uiFont_, &overviewControls_);
        cardFont_[i] = AddControl(0, L"STATIC", L"", SS_LEFT, 210, y + 48, 360, 20, 0, uiFont_, &overviewControls_);
        cardSwitchBtn_[i] = AddControl(0, L"BUTTON", L"", BS_PUSHBUTTON, 670, y + 18, 130, 34, switchIds[i], uiBoldFont_, &overviewControls_);
    }
    bijoyModeCaption_ = AddControl(0, L"STATIC", L"", SS_LEFT, 210, 434, 240, 22, 0, uiBoldFont_, &overviewControls_);
    bijoyModeCombo_ = AddControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 210, 460, 340, 120, ID_OV_BIJOY_MODE_COMBO, uiFont_, &overviewControls_);
    bijoyModeNote_ = AddControl(0, L"STATIC", L"", SS_LEFT, 210, 496, 590, 42, 0, uiFont_, &overviewControls_);

    // --- Fonts panel ---
    fontsHeading_ = AddControl(0, L"STATIC", L"", SS_LEFT, 198, 92, 600, 26, 0, uiBoldFont_, &fontControls_);
    fontEngineCombo_ = AddControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 202, 130, 220, 120, ID_FONT_ENGINE_COMBO, uiFont_, &fontControls_);
    fontFamilyCombo_ = AddControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 202, 168, 320, 220, ID_FONT_FAMILY_COMBO, uiFont_, &fontControls_);
    fontRefreshBtn_ = AddControl(0, L"BUTTON", L"", BS_PUSHBUTTON, 538, 166, 128, 30, ID_FONT_REFRESH_BTN, uiFont_, &fontControls_);
    fontRestoreBtn_ = AddControl(0, L"BUTTON", L"", BS_PUSHBUTTON, 674, 166, 134, 30, ID_FONT_RESTORE_BTN, uiFont_, &fontControls_);

    fontPreviewCaption_ = AddControl(0, L"STATIC", L"", SS_LEFT, 202, 218, 200, 20, 0, uiBoldFont_, &fontControls_);
    fontPreviewText_ = AddControl(WS_EX_CLIENTEDGE, L"STATIC", L"", SS_LEFT | SS_NOPREFIX, 202, 242, 606, 78, 0, previewFont_, &fontControls_);
    fontLicenseCaption_ = AddControl(0, L"STATIC", L"", SS_LEFT, 202, 336, 200, 20, 0, uiBoldFont_, &fontControls_);
    fontLicenseText_ = AddControl(0, L"STATIC", L"", SS_LEFT, 202, 360, 606, 62, 0, uiFont_, &fontControls_);
    fontScopeNote_ = AddControl(0, L"STATIC", L"", SS_LEFT, 202, 438, 606, 70, 0, uiFont_, &fontControls_);

    // --- General panel ---
    generalHeading_ = AddControl(0, L"STATIC", L"", SS_LEFT, 198, 92, 600, 26, 0, uiBoldFont_, &generalControls_);
    langCaption_ = AddControl(0, L"STATIC", L"", SS_LEFT, 204, 130, 180, 22, 0, uiFont_, &generalControls_);
    langCombo_ = AddControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 392, 126, 220, 100, ID_GEN_LANG_COMBO, uiFont_, &generalControls_);
    SendMessageW(langCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"বাংলা (bn-BD)"));
    SendMessageW(langCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"English (en-US)"));

    defaultEngineCaption_ = AddControl(0, L"STATIC", L"", SS_LEFT, 204, 164, 180, 22, 0, uiFont_, &generalControls_);
    defaultEngineCombo_ = AddControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 392, 160, 220, 120, ID_GEN_DEFAULT_ENGINE_COMBO, uiFont_, &generalControls_);

    interfaceModeCaption_ = AddControl(0, L"STATIC", L"", SS_LEFT, 204, 198, 180, 22, 0, uiFont_, &generalControls_);
    interfaceModeCombo_ = AddControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 392, 194, 280, 100, ID_GEN_INTERFACE_MODE_COMBO, uiFont_, &generalControls_);

    chkStartup_ = AddControl(0, L"BUTTON", L"", BS_AUTOCHECKBOX, 204, 232, 580, 24, ID_GEN_STARTUP_CHK, uiFont_, &generalControls_);
    chkStatusIndicator_ = AddControl(0, L"BUTTON", L"", BS_AUTOCHECKBOX, 204, 258, 560, 24, ID_GEN_STATUS_CHK, uiFont_, &generalControls_);
    chkPreviewBar_ = AddControl(0, L"BUTTON", L"", BS_AUTOCHECKBOX, 204, 284, 560, 24, ID_GEN_PREVIEW_CHK, uiFont_, &generalControls_);
    chkSound_ = AddControl(0, L"BUTTON", L"", BS_AUTOCHECKBOX, 204, 310, 560, 24, ID_GEN_SOUND_CHK, uiFont_, &generalControls_);
    chkCommitFocus_ = AddControl(0, L"BUTTON", L"", BS_AUTOCHECKBOX, 204, 336, 560, 24, ID_GEN_COMMIT_FOCUS_CHK, uiFont_, &generalControls_);
    chkCommitSwitch_ = AddControl(0, L"BUTTON", L"", BS_AUTOCHECKBOX, 204, 362, 560, 24, ID_GEN_COMMIT_SWITCH_CHK, uiFont_, &generalControls_);

    chkEnableProvat_ = AddControl(0, L"BUTTON", L"", BS_AUTOCHECKBOX, 204, 400, 560, 24, ID_GEN_ENABLE_PROVAT_CHK, uiFont_, &generalControls_);
    chkEnableBijoy_ = AddControl(0, L"BUTTON", L"", BS_AUTOCHECKBOX, 204, 426, 560, 24, ID_GEN_ENABLE_BIJOY_CHK, uiFont_, &generalControls_);
    chkEnableEnglish_ = AddControl(0, L"BUTTON", L"", BS_AUTOCHECKBOX, 204, 452, 560, 24, ID_GEN_ENABLE_ENGLISH_CHK, uiFont_, &generalControls_);
    chkEnglishPassThrough_ = AddControl(0, L"BUTTON", L"", BS_AUTOCHECKBOX, 204, 486, 560, 24, ID_GEN_ENGLISH_PASSTHROUGH_CHK, uiFont_, &generalControls_);

    // --- Shortcuts panel ---
    shortcutsHeading_ = AddControl(0, L"STATIC", L"", SS_LEFT, 198, 92, 600, 26, 0, uiBoldFont_, &shortcutControls_);
    const UINT hkBase[3] = {ID_HK_CTRL_0, ID_HK_CTRL_1, ID_HK_CTRL_2};
    for (int i = 0; i < 3; ++i) {
        const int y = 136 + i * 96;
        shortcutTitle_[i] = AddControl(0, L"STATIC", L"", SS_LEFT, 204, y, 220, 22, 0, uiBoldFont_, &shortcutControls_);
        shortcutCurrent_[i] = AddControl(0, L"STATIC", L"", SS_RIGHT, 440, y, 360, 22, 0, uiFont_, &shortcutControls_);
        shortcutCtrl_[i] = AddControl(0, L"BUTTON", L"Ctrl", BS_AUTOCHECKBOX, 204, y + 30, 62, 24, hkBase[i], uiFont_, &shortcutControls_);
        shortcutAlt_[i] = AddControl(0, L"BUTTON", L"Alt", BS_AUTOCHECKBOX, 272, y + 30, 56, 24, hkBase[i] + 1, uiFont_, &shortcutControls_);
        shortcutShift_[i] = AddControl(0, L"BUTTON", L"Shift", BS_AUTOCHECKBOX, 334, y + 30, 68, 24, hkBase[i] + 2, uiFont_, &shortcutControls_);
        shortcutKeyCombo_[i] = AddControl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 416, y + 28, 120, 220, hkBase[i] + 3, uiFont_, &shortcutControls_);
        PopulateKeyCombo(shortcutKeyCombo_[i]);
        shortcutApplyBtn_[i] = AddControl(0, L"BUTTON", L"", BS_PUSHBUTTON, 560, y + 26, 140, 30, hkBase[i] + 4, uiBoldFont_, &shortcutControls_);
    }
    shortcutAltGrNote_ = AddControl(0, L"STATIC", L"", SS_LEFT, 204, 438, 600, 36, 0, uiFont_, &shortcutControls_);
    shortcutConflictNote_ = AddControl(0, L"STATIC", L"", SS_LEFT, 204, 480, 600, 36, 0, uiFont_, &shortcutControls_);

    // --- About panel ---
    aboutHeading_ = AddControl(0, L"STATIC", L"", SS_LEFT, 198, 92, 600, 26, 0, uiBoldFont_, &aboutControls_);
    aboutProduct_ = AddControl(0, L"STATIC", L"", SS_LEFT, 204, 134, 600, 26, 0, titleFont_, &aboutControls_);
    aboutVersion_ = AddControl(0, L"STATIC", L"", SS_LEFT, 204, 174, 600, 24, 0, uiFont_, &aboutControls_);
    aboutPlatform_ = AddControl(0, L"STATIC", L"", SS_LEFT, 204, 204, 600, 24, 0, uiFont_, &aboutControls_);
    aboutArch_ = AddControl(0, L"STATIC", L"", SS_LEFT, 204, 244, 600, 62, 0, uiFont_, &aboutControls_);
    aboutFontPolicy_ = AddControl(0, L"STATIC", L"", SS_LEFT, 204, 318, 600, 62, 0, uiFont_, &aboutControls_);
    aboutBijoyNote_ = AddControl(0, L"STATIC", L"", SS_LEFT, 204, 392, 600, 62, 0, uiFont_, &aboutControls_);
}

void DesktopWindow::PopulateKeyCombo(HWND combo) {
    for (char ch = 'A'; ch <= 'Z'; ++ch) {
        wchar_t label[2] = {static_cast<wchar_t>(ch), L'\0'};
        SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
    }
    for (char ch = '0'; ch <= '9'; ++ch) {
        wchar_t label[2] = {static_cast<wchar_t>(ch), L'\0'};
        SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
    }
    for (int f = 1; f <= 12; ++f) {
        std::wstring label = L"F" + std::to_wstring(f);
        SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
    }
}

void DesktopWindow::RefreshAllText() {
    suppressingEvents_ = true;
    const auto& s = viewModel_.GetStrings();

    SetTextUtf8(headerTitle_, s.appTitle);
    SetTextUtf8(headerSubtitle_, s.appSubtitle);

    SetTextUtf8(navButtons_[0], s.navOverview);
    SetTextUtf8(navButtons_[1], s.navFonts);
    SetTextUtf8(navButtons_[2], s.navGeneral);
    SetTextUtf8(navButtons_[3], s.navShortcuts);
    SetTextUtf8(navButtons_[4], s.navAbout);

    SetTextUtf8(saveButton_, s.btnSave);
    SetTextUtf8(reloadButton_, s.btnReload);
    SetTextUtf8(resetSectionButton_, s.btnResetSection);
    SetTextUtf8(resetAllButton_, s.btnResetAll);

    RefreshOverviewPanel();
    RefreshFontsPanel();
    RefreshGeneralPanel();
    RefreshShortcutsPanel();
    RefreshAboutPanel();
    RefreshStatusBar();

    suppressingEvents_ = false;
}

void DesktopWindow::RefreshOverviewPanel() {
    const auto& s = viewModel_.GetStrings();
    SetTextUtf8(overviewHeading_, s.overviewHeading);

    const std::wstring badge = Utf8ToWide(s.activeLayoutLabel) + L": " +
                               Utf16ToWide(EngineIdToDisplayNameUtf16(viewModel_.GetActiveEngineId()));
    SetWindowTextW(activeBadgeLabel_, badge.c_str());

    const auto cards = viewModel_.GetLayoutCards();
    for (std::size_t i = 0; i < cards.size() && i < 3; ++i) {
        const auto& c = cards[i];
        std::wstring title = Utf16ToWide(c.displayNameUtf16) + L" (" + Utf8ToWide(c.englishName) + L")";
        SetWindowTextW(cardTitle_[i], title.c_str());
        SetTextUtf8(cardShortcut_[i], c.shortcutText);
        SetTextUtf8(cardFont_[i], c.resolvedPreviewFont);

        if (!c.enabled) {
            SetTextUtf8(cardSwitchBtn_[i], s.btnDisabled);
            EnableWindow(cardSwitchBtn_[i], FALSE);
        } else if (c.active) {
            SetTextUtf8(cardSwitchBtn_[i], s.btnActive);
            EnableWindow(cardSwitchBtn_[i], FALSE);
        } else {
            SetTextUtf8(cardSwitchBtn_[i], s.btnActivate);
            EnableWindow(cardSwitchBtn_[i], TRUE);
        }
    }

    SetTextUtf8(bijoyModeCaption_, s.bijoyModeLabel);
    SendMessageW(bijoyModeCombo_, CB_RESETCONTENT, 0, 0);
    SendMessageW(bijoyModeCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(Utf8ToWide(s.bijoyModeUnicode).c_str()));
    SendMessageW(bijoyModeCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(Utf8ToWide(s.bijoyModeClassicAnsi).c_str()));
    const int modeIdx =
        (viewModel_.GetSettings().GetLayout().bijoyOutputMode == bijoy::BijoyOutputMode::ClassicAnsi) ? 1 : 0;
    SendMessageW(bijoyModeCombo_, CB_SETCURSEL, static_cast<WPARAM>(modeIdx), 0);
    SetTextUtf8(bijoyModeNote_, s.bijoyAnsiTableNote);
}

void DesktopWindow::RefreshFontsPanel() {
    const auto& s = viewModel_.GetStrings();
    SetTextUtf8(fontsHeading_, s.fontsHeading);
    SetTextUtf8(fontRefreshBtn_, s.btnRefreshFonts);
    SetTextUtf8(fontRestoreBtn_, s.btnRestoreDefault);
    SetTextUtf8(fontPreviewCaption_, s.fontPreviewLabel);
    SetTextUtf8(fontLicenseCaption_, s.fontLicenseLabel);
    SetTextUtf8(fontScopeNote_, s.windowsFontScopeNote);

    SendMessageW(fontEngineCombo_, CB_RESETCONTENT, 0, 0);
    int selectedEngineIdx = 0;
    for (int i = 0; i < 3; ++i) {
        const std::wstring name = Utf16ToWide(EngineIdToDisplayNameUtf16(kEngineOrder[i]));
        SendMessageW(fontEngineCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name.c_str()));
        if (kEngineOrder[i] == selectedFontEngine_) {
            selectedEngineIdx = i;
        }
    }
    SendMessageW(fontEngineCombo_, CB_SETCURSEL, static_cast<WPARAM>(selectedEngineIdx), 0);

    const auto preview = viewModel_.GetFontPreview(selectedFontEngine_);
    SendMessageW(fontFamilyCombo_, CB_RESETCONTENT, 0, 0);

    int selectedIdx = -1;
    for (std::size_t i = 0; i < preview.availableFonts.size(); ++i) {
        const std::wstring fam = Utf8ToWide(preview.availableFonts[i].familyName);
        SendMessageW(fontFamilyCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(fam.c_str()));
        if (fonts::FontScanner::EqualsIgnoreCase(
                preview.availableFonts[i].familyName, preview.selectedFont)) {
            selectedIdx = static_cast<int>(i);
        }
    }
    if (selectedIdx < 0 && !preview.selectedFont.empty()) {
        const std::wstring sel = Utf8ToWide(preview.selectedFont);
        selectedIdx = static_cast<int>(
            SendMessageW(fontFamilyCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(sel.c_str())));
    }
    if (selectedIdx >= 0) {
        SendMessageW(fontFamilyCombo_, CB_SETCURSEL, static_cast<WPARAM>(selectedIdx), 0);
    }

    UpdateFontPreviewControl();
    SetTextUtf8(fontLicenseText_, preview.licenseNotice);
}

void DesktopWindow::UpdateFontPreviewControl() {
    const auto preview = viewModel_.GetFontPreview(selectedFontEngine_);
    if (previewFont_ != nullptr) {
        DeleteObject(previewFont_);
        previewFont_ = nullptr;
    }
    const std::wstring fontName = Utf8ToWide(preview.resolvedPreviewFont);
    previewFont_ = MakeFont(
        fontName.empty() ? L"Nirmala UI" : fontName.c_str(), 14, FW_NORMAL, dpi_);
    SendMessageW(fontPreviewText_, WM_SETFONT, reinterpret_cast<WPARAM>(previewFont_), TRUE);
    SetWindowTextW(fontPreviewText_, Utf16ToWide(preview.sampleUtf16).c_str());
}

void DesktopWindow::RefreshGeneralPanel() {
    const auto& s = viewModel_.GetStrings();
    const auto& g = viewModel_.GetSettings().GetGeneral();
    const auto& l = viewModel_.GetSettings().GetLayout();

    SetTextUtf8(generalHeading_, s.generalHeading);
    SetTextUtf8(langCaption_, s.labelUiLanguage);
    SendMessageW(langCombo_, CB_SETCURSEL, (g.uiLanguage == "en-US") ? 1 : 0, 0);

    SetTextUtf8(defaultEngineCaption_, s.labelDefaultEngine);
    SendMessageW(defaultEngineCombo_, CB_RESETCONTENT, 0, 0);
    int defIdx = 2;
    for (int i = 0; i < 3; ++i) {
        const std::wstring name = Utf16ToWide(EngineIdToDisplayNameUtf16(kEngineOrder[i]));
        SendMessageW(defaultEngineCombo_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name.c_str()));
        if (kEngineOrder[i] == l.defaultActiveEngine) {
            defIdx = i;
        }
    }
    SendMessageW(defaultEngineCombo_, CB_SETCURSEL, static_cast<WPARAM>(defIdx), 0);

    SetTextUtf8(interfaceModeCaption_, s.labelInterfaceMode);
    SendMessageW(interfaceModeCombo_, CB_RESETCONTENT, 0, 0);
    SendMessageW(interfaceModeCombo_, CB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>(Utf8ToWide(s.modeFloatingBar).c_str()));
    SendMessageW(interfaceModeCombo_, CB_ADDSTRING, 0,
                 reinterpret_cast<LPARAM>(Utf8ToWide(s.modeTaskbar).c_str()));
    const int modeIdx = (g.interfaceMode == settings::InterfaceMode::Taskbar) ? 1 : 0;
    SendMessageW(interfaceModeCombo_, CB_SETCURSEL, static_cast<WPARAM>(modeIdx), 0);

    SetTextUtf8(chkStartup_, s.labelLaunchOnStartup);
    SetChecked(chkStartup_, g.launchOnStartup);
    SetTextUtf8(chkStatusIndicator_, s.labelShowStatusIndicator);
    SetChecked(chkStatusIndicator_, g.showStatusIndicator);
    SetTextUtf8(chkPreviewBar_, s.labelShowPreviewBar);
    SetChecked(chkPreviewBar_, g.showPreviewBar);
    SetTextUtf8(chkSound_, s.labelSoundFeedback);
    SetChecked(chkSound_, g.soundFeedback);
    SetTextUtf8(chkCommitFocus_, s.labelCommitOnFocusLoss);
    SetChecked(chkCommitFocus_, g.commitCompositionOnFocusLoss);
    SetTextUtf8(chkCommitSwitch_, s.labelCommitOnEngineSwitch);
    SetChecked(chkCommitSwitch_, g.commitCompositionOnEngineSwitch);

    SetTextUtf8(chkEnableProvat_, s.labelEnableProvat);
    SetChecked(chkEnableProvat_, l.provatFeriEnabled);
    SetTextUtf8(chkEnableBijoy_, s.labelEnableBijoy);
    SetChecked(chkEnableBijoy_, l.bijoy52Enabled);
    SetTextUtf8(chkEnableEnglish_, s.labelEnableEnglish);
    SetChecked(chkEnableEnglish_, l.englishEnabled);
    SetTextUtf8(chkEnglishPassThrough_, s.labelEnglishPassThrough);
    SetChecked(chkEnglishPassThrough_, l.englishPassThroughMode);
}

void DesktopWindow::SyncShortcutControls(
    const HotkeyBinding& binding,
    HWND ctrlCheck,
    HWND altCheck,
    HWND shiftCheck,
    HWND keyCombo,
    HWND currentLabel) {
    SetChecked(ctrlCheck, HasModifier(binding.modifiers, ModifierFlags::Ctrl));
    SetChecked(altCheck, HasModifier(binding.modifiers, ModifierFlags::Alt));
    SetChecked(shiftCheck, HasModifier(binding.modifiers, ModifierFlags::Shift));

    const std::wstring keyLabel = Utf8ToWide(settings::HotkeySettings::VirtualKeyToLabel(binding.virtualKey));
    const LRESULT idx = SendMessageW(
        keyCombo, CB_FINDSTRINGEXACT, static_cast<WPARAM>(-1),
        reinterpret_cast<LPARAM>(keyLabel.c_str()));
    if (idx != CB_ERR) {
        SendMessageW(keyCombo, CB_SETCURSEL, static_cast<WPARAM>(idx), 0);
    }
    SetTextUtf8(currentLabel, binding.displayText);
}

void DesktopWindow::RefreshShortcutsPanel() {
    const auto& s = viewModel_.GetStrings();
    const auto& hk = viewModel_.GetSettings().GetHotkeys();

    SetTextUtf8(shortcutsHeading_, s.shortcutsHeading);
    for (int i = 0; i < 3; ++i) {
        const std::wstring title = Utf16ToWide(EngineIdToDisplayNameUtf16(kEngineOrder[i]));
        SetWindowTextW(shortcutTitle_[i], title.c_str());
        SetTextUtf8(shortcutApplyBtn_[i], s.btnApplyShortcut);
        SyncShortcutControls(
            hk.GetBinding(kEngineOrder[i]),
            shortcutCtrl_[i],
            shortcutAlt_[i],
            shortcutShift_[i],
            shortcutKeyCombo_[i],
            shortcutCurrent_[i]);
    }
    SetTextUtf8(shortcutAltGrNote_, s.shortcutsAltGrNote);
    SetTextUtf8(shortcutConflictNote_, s.shortcutsNoSilentOverrideNote);
}

void DesktopWindow::RefreshAboutPanel() {
    const auto& s = viewModel_.GetStrings();
    const auto info = viewModel_.GetAppInfo();

    SetTextUtf8(aboutHeading_, s.aboutHeading);
    SetTextUtf8(aboutProduct_, info.productName);
    SetTextUtf8(aboutVersion_, std::string(s.aboutVersionLabel) + " " + info.version);
    SetTextUtf8(aboutPlatform_, std::string(s.aboutPlatformLabel) + " " + info.platform);
    SetTextUtf8(aboutArch_, info.architectureSummary);
    SetTextUtf8(aboutFontPolicy_, info.fontPolicySummary);
    SetTextUtf8(aboutBijoyNote_, info.bijoyAnsiNote);
}

void DesktopWindow::RefreshStatusBar() {
    SetTextUtf8(statusLabel_, viewModel_.GetStatusBanner().message);
}

void DesktopWindow::UpdateTabVisibility() {
    const UiTab tab = viewModel_.GetActiveTab();
    auto setVisible = [](const std::vector<HWND>& ctrls, bool show) {
        const int cmd = show ? SW_SHOW : SW_HIDE;
        for (HWND h : ctrls) {
            ShowWindow(h, cmd);
        }
    };
    setVisible(overviewControls_, tab == UiTab::Overview);
    setVisible(fontControls_, tab == UiTab::Fonts);
    setVisible(generalControls_, tab == UiTab::General);
    setVisible(shortcutControls_, tab == UiTab::Shortcuts);
    setVisible(aboutControls_, tab == UiTab::About);
}

void DesktopWindow::ApplySelectedShortcut(
    EngineId engineId,
    UINT ctrlId,
    UINT altId,
    UINT shiftId,
    UINT keyComboId) {
    ModifierFlags mods = ModifierFlags::None;
    if (IsChecked(GetDlgItem(hwnd_, static_cast<int>(ctrlId)))) {
        mods |= ModifierFlags::Ctrl;
    }
    if (IsChecked(GetDlgItem(hwnd_, static_cast<int>(altId)))) {
        mods |= ModifierFlags::Alt;
    }
    if (IsChecked(GetDlgItem(hwnd_, static_cast<int>(shiftId)))) {
        mods |= ModifierFlags::Shift;
    }
    const std::string keyText = GetComboSelectedText(GetDlgItem(hwnd_, static_cast<int>(keyComboId)));
    const std::uint32_t vk = settings::HotkeySettings::LabelToVirtualKey(keyText);
    (void)viewModel_.UpdateHotkey(engineId, mods, vk);
    RefreshShortcutsPanel();
    RefreshOverviewPanel();
    RefreshStatusBar();
}

void DesktopWindow::HandleCommand(UINT controlId, UINT notifyCode) {
    if (suppressingEvents_) {
        return;
    }

    switch (controlId) {
        case ID_NAV_OVERVIEW:
            viewModel_.SetActiveTab(UiTab::Overview);
            UpdateTabVisibility();
            break;
        case ID_NAV_FONTS:
            viewModel_.SetActiveTab(UiTab::Fonts);
            UpdateTabVisibility();
            break;
        case ID_NAV_GENERAL:
            viewModel_.SetActiveTab(UiTab::General);
            UpdateTabVisibility();
            break;
        case ID_NAV_SHORTCUTS:
            viewModel_.SetActiveTab(UiTab::Shortcuts);
            UpdateTabVisibility();
            break;
        case ID_NAV_ABOUT:
            viewModel_.SetActiveTab(UiTab::About);
            UpdateTabVisibility();
            break;

        case ID_BTN_SAVE:
            (void)viewModel_.SavePreferences();
            RefreshStatusBar();
            break;
        case ID_BTN_RELOAD:
            (void)viewModel_.LoadPreferences();
            RefreshAllText();
            break;
        case ID_BTN_RESET_SECTION: {
            settings::SettingsSection sec = settings::SettingsSection::All;
            switch (viewModel_.GetActiveTab()) {
                case UiTab::Fonts: sec = settings::SettingsSection::Fonts; break;
                case UiTab::General: sec = settings::SettingsSection::General; break;
                case UiTab::Shortcuts: sec = settings::SettingsSection::Hotkeys; break;
                case UiTab::Overview: sec = settings::SettingsSection::Layout; break;
                default: break;
            }
            (void)viewModel_.ResetSection(sec);
            RefreshAllText();
            break;
        }
        case ID_BTN_RESET_ALL:
            (void)viewModel_.ResetAll();
            RefreshAllText();
            break;

        case ID_OV_SWITCH_PROVAT:
        case ID_TRAY_PROVAT:
            (void)viewModel_.SwitchLayout(EngineId::ProvatFeri);
            SyncActiveEngineIndicators();
            RefreshOverviewPanel();
            RefreshStatusBar();
            break;
        case ID_OV_SWITCH_BIJOY:
        case ID_TRAY_BIJOY:
            (void)viewModel_.SwitchLayout(EngineId::Bijoy52);
            SyncActiveEngineIndicators();
            RefreshOverviewPanel();
            RefreshStatusBar();
            break;
        case ID_OV_SWITCH_ENGLISH:
        case ID_TRAY_ENGLISH:
            (void)viewModel_.SwitchLayout(EngineId::English);
            SyncActiveEngineIndicators();
            RefreshOverviewPanel();
            RefreshStatusBar();
            break;

        case ID_OV_BIJOY_MODE_COMBO:
            if (notifyCode == CBN_SELCHANGE) {
                const LRESULT idx = SendMessageW(bijoyModeCombo_, CB_GETCURSEL, 0, 0);
                (void)viewModel_.SetBijoyOutputMode(
                    idx == 1 ? bijoy::BijoyOutputMode::ClassicAnsi : bijoy::BijoyOutputMode::Unicode);
                RefreshStatusBar();
            }
            break;

        case ID_FONT_ENGINE_COMBO:
            if (notifyCode == CBN_SELCHANGE) {
                const LRESULT idx = SendMessageW(fontEngineCombo_, CB_GETCURSEL, 0, 0);
                if (idx >= 0 && idx < 3) {
                    selectedFontEngine_ = kEngineOrder[idx];
                    RefreshFontsPanel();
                }
            }
            break;
        case ID_FONT_FAMILY_COMBO:
            if (notifyCode == CBN_SELCHANGE) {
                const std::string chosen = GetComboSelectedText(fontFamilyCombo_);
                if (!chosen.empty()) {
                    (void)viewModel_.SetEngineFont(selectedFontEngine_, chosen);
                    UpdateFontPreviewControl();
                    SetTextUtf8(fontLicenseText_, viewModel_.GetFontPreview(selectedFontEngine_).licenseNotice);
                    RefreshOverviewPanel();
                    RefreshStatusBar();
                }
            }
            break;
        case ID_FONT_REFRESH_BTN:
            (void)viewModel_.RefreshFonts();
            RefreshFontsPanel();
            RefreshStatusBar();
            break;
        case ID_FONT_RESTORE_BTN:
            (void)viewModel_.RestoreEngineDefaultFont(selectedFontEngine_);
            RefreshFontsPanel();
            RefreshOverviewPanel();
            RefreshStatusBar();
            break;

        case ID_GEN_LANG_COMBO:
            if (notifyCode == CBN_SELCHANGE) {
                const LRESULT idx = SendMessageW(langCombo_, CB_GETCURSEL, 0, 0);
                (void)viewModel_.SetUiLanguage(idx == 1 ? "en-US" : "bn-BD");
                RefreshAllText();
            }
            break;
        case ID_GEN_DEFAULT_ENGINE_COMBO:
            if (notifyCode == CBN_SELCHANGE) {
                const LRESULT idx = SendMessageW(defaultEngineCombo_, CB_GETCURSEL, 0, 0);
                if (idx >= 0 && idx < 3) {
                    (void)viewModel_.SetDefaultActiveEngine(kEngineOrder[idx]);
                    RefreshStatusBar();
                }
            }
            break;
        case ID_GEN_INTERFACE_MODE_COMBO:
            if (notifyCode == CBN_SELCHANGE) {
                const LRESULT idx = SendMessageW(interfaceModeCombo_, CB_GETCURSEL, 0, 0);
                const settings::InterfaceMode chosen =
                    (idx == 1) ? settings::InterfaceMode::Taskbar
                               : settings::InterfaceMode::FloatingBar;
                (void)lifecycle_.SetInterfaceMode(chosen, true);
                RefreshStatusBar();
            }
            break;
        case ID_GEN_STARTUP_CHK: {
            const bool wantEnabled = IsChecked(chkStartup_);
            const Status status = viewModel_.SetLaunchOnStartup(wantEnabled);
            if (!status.IsOk()) {
                // Revert checkbox cleanly on registry failure (Section 13.5).
                suppressingEvents_ = true;
                SetChecked(chkStartup_, viewModel_.GetSettings().GetGeneral().launchOnStartup);
                suppressingEvents_ = false;
            } else {
                (void)viewModel_.SavePreferences();
            }
            RefreshStatusBar();
            break;
        }
        case ID_GEN_STATUS_CHK:
        case ID_GEN_PREVIEW_CHK:
        case ID_GEN_SOUND_CHK:
        case ID_GEN_COMMIT_FOCUS_CHK:
        case ID_GEN_COMMIT_SWITCH_CHK: {
            auto general = viewModel_.GetSettings().GetGeneral();
            general.showStatusIndicator = IsChecked(chkStatusIndicator_);
            general.showPreviewBar = IsChecked(chkPreviewBar_);
            general.soundFeedback = IsChecked(chkSound_);
            general.commitCompositionOnFocusLoss = IsChecked(chkCommitFocus_);
            general.commitCompositionOnEngineSwitch = IsChecked(chkCommitSwitch_);
            (void)viewModel_.UpdateGeneralSettings(general);
            RefreshStatusBar();
            break;
        }
        case ID_GEN_ENABLE_PROVAT_CHK:
            (void)viewModel_.SetEngineEnabled(EngineId::ProvatFeri, IsChecked(chkEnableProvat_));
            RefreshGeneralPanel();
            RefreshOverviewPanel();
            RefreshStatusBar();
            break;
        case ID_GEN_ENABLE_BIJOY_CHK:
            (void)viewModel_.SetEngineEnabled(EngineId::Bijoy52, IsChecked(chkEnableBijoy_));
            RefreshGeneralPanel();
            RefreshOverviewPanel();
            RefreshStatusBar();
            break;
        case ID_GEN_ENABLE_ENGLISH_CHK:
            (void)viewModel_.SetEngineEnabled(EngineId::English, IsChecked(chkEnableEnglish_));
            RefreshGeneralPanel();
            RefreshOverviewPanel();
            RefreshStatusBar();
            break;
        case ID_GEN_ENGLISH_PASSTHROUGH_CHK:
            (void)viewModel_.SetEnglishPassThroughMode(IsChecked(chkEnglishPassThrough_));
            RefreshStatusBar();
            break;

        case ID_HK_APPLY_0:
            ApplySelectedShortcut(EngineId::ProvatFeri, ID_HK_CTRL_0, ID_HK_ALT_0, ID_HK_SHIFT_0, ID_HK_KEY_0);
            break;
        case ID_HK_APPLY_1:
            ApplySelectedShortcut(EngineId::Bijoy52, ID_HK_CTRL_1, ID_HK_ALT_1, ID_HK_SHIFT_1, ID_HK_KEY_1);
            break;
        case ID_HK_APPLY_2:
            ApplySelectedShortcut(EngineId::English, ID_HK_CTRL_2, ID_HK_ALT_2, ID_HK_SHIFT_2, ID_HK_KEY_2);
            break;

        case ID_TRAY_FLOATING_MODE:
            (void)lifecycle_.SetInterfaceMode(settings::InterfaceMode::FloatingBar, true);
            RefreshGeneralPanel();
            RefreshStatusBar();
            break;
        case ID_TRAY_OPEN:
            OpenSettingsWindow();
            break;
        case ID_TRAY_EXIT:
            RequestExitWithConfirmation();
            break;

        default:
            break;
    }
}

void DesktopWindow::AddTrayIcon() {
    if (trayAdded_) {
        return;  // Guard against duplicate tray icons.
    }
    trayData_ = {};
    trayData_.cbSize = sizeof(trayData_);
    trayData_.hWnd = hwnd_;
    trayData_.uID = kTrayIconId;
    trayData_.uFlags = NIF_MESSAGE | NIF_ICON | NIF_TIP;
    trayData_.uCallbackMessage = kTrayCallbackMsg;
    trayData_.hIcon = (appIconSmall_ != nullptr) ? appIconSmall_ : LoadIconW(nullptr, IDI_APPLICATION);
    wcscpy_s(trayData_.szTip, L"PROBHAT FERI");
    trayAdded_ = (Shell_NotifyIconW(NIM_ADD, &trayData_) == TRUE);
}

void DesktopWindow::RemoveTrayIcon() {
    if (trayAdded_) {
        Shell_NotifyIconW(NIM_DELETE, &trayData_);
        trayAdded_ = false;
    }
}

void DesktopWindow::ShowTrayMenu() {
    HMENU menu = CreatePopupMenu();
    if (menu == nullptr) {
        return;
    }
    const auto& s = viewModel_.GetStrings();
    const EngineId active = viewModel_.GetActiveEngineId();

    auto appendEngine = [&](UINT id, EngineId engine) {
        UINT flags = MF_STRING;
        if (active == engine) {
            flags |= MF_CHECKED;
        }
        AppendMenuW(menu, flags, id, Utf16ToWide(EngineIdToDisplayNameUtf16(engine)).c_str());
    };

    appendEngine(ID_TRAY_PROVAT, EngineId::ProvatFeri);
    appendEngine(ID_TRAY_BIJOY, EngineId::Bijoy52);
    appendEngine(ID_TRAY_ENGLISH, EngineId::English);
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_TRAY_FLOATING_MODE, Utf8ToWide(s.traySwitchToFloating).c_str());
    AppendMenuW(menu, MF_STRING, ID_TRAY_OPEN, Utf8ToWide(s.trayOpenSettings).c_str());
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_TRAY_EXIT, Utf8ToWide(s.trayExit).c_str());

    POINT pt{};
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd_);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON | TPM_BOTTOMALIGN, pt.x, pt.y, 0, hwnd_, nullptr);
    PostMessageW(hwnd_, WM_NULL, 0, 0);
    DestroyMenu(menu);
}

}  // namespace probhat_feri::ui

#endif  // _WIN32
