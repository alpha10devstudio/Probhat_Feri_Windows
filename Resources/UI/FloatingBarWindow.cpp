#include "FloatingBarWindow.h"

#ifdef _WIN32

#include <algorithm>
#include <windowsx.h>

namespace probhat_feri::ui {

namespace {

constexpr wchar_t kFloatingClassName[] = L"ProbhatFeriFloatingBarClass";

// Interactive hit zones inside the compact Floating Bar.
enum Zone : int {
    ZONE_NONE = -1,
    ZONE_DRAG = 0,
    ZONE_PROVAT = 1,
    ZONE_BIJOY = 2,
    ZONE_ENGLISH = 3,
    ZONE_SETTINGS = 4,
    ZONE_TASKBAR = 5,
    ZONE_EXIT = 6
};

constexpr COLORREF kBarBg = RGB(20, 31, 56);
constexpr COLORREF kBarBorder = RGB(56, 82, 130);
constexpr COLORREF kChipInactive = RGB(35, 51, 86);
constexpr COLORREF kChipHover = RGB(52, 74, 120);
constexpr COLORREF kChipActive = RGB(29, 78, 216);
constexpr COLORREF kExitHover = RGB(185, 28, 28);
constexpr COLORREF kTextWhite = RGB(255, 255, 255);
constexpr COLORREF kTextMuted = RGB(203, 213, 225);

[[nodiscard]] int ScalePx(int px, UINT dpi) noexcept {
    return MulDiv(px, static_cast<int>(dpi), 96);
}

[[nodiscard]] HFONT MakeBarFont(const wchar_t* face, int ptSize, int weight, UINT dpi) {
    return CreateFontW(
        -MulDiv(ptSize, static_cast<int>(dpi), 72),
        0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, face);
}

}  // namespace

FloatingBarWindow::FloatingBarWindow(Callbacks callbacks)
    : callbacks_(std::move(callbacks)) {}

FloatingBarWindow::~FloatingBarWindow() {
    Destroy();
}

bool FloatingBarWindow::Create(
    HINSTANCE hInstance,
    HICON logoIcon,
    int savedX,
    int savedY) {
    if (hwnd_ != nullptr) {
        return true;  // Strictly prevent duplicate Floating Bar windows.
    }

    hInstance_ = hInstance;
    logoIcon_ = logoIcon;

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_DROPSHADOW;
    wc.lpfnWndProc = FloatingBarWindow::WindowProc;
    wc.hInstance = hInstance_;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hIcon = logoIcon_;
    wc.hbrBackground = nullptr;
    wc.lpszClassName = kFloatingClassName;

    if (RegisterClassExW(&wc) == 0 && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return false;
    }

    HDC screenDc = GetDC(nullptr);
    if (screenDc != nullptr) {
        dpi_ = static_cast<UINT>(GetDeviceCaps(screenDc, LOGPIXELSX));
        ReleaseDC(nullptr, screenDc);
    }
    if (dpi_ == 0) {
        dpi_ = 96;
    }

    barWidth_ = ScalePx(316, dpi_);
    barHeight_ = ScalePx(42, dpi_);

    RECT work{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
    int posX = (savedX >= 0) ? savedX : (work.right - barWidth_ - ScalePx(24, dpi_));
    int posY = (savedY >= 0) ? savedY : (work.bottom - barHeight_ - ScalePx(20, dpi_));
    ClampToWorkArea(posX, posY);

    hwnd_ = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        kFloatingClassName,
        L"PROBHAT FERI",
        WS_POPUP,
        posX,
        posY,
        barWidth_,
        barHeight_,
        nullptr,
        nullptr,
        hInstance_,
        this);

    if (hwnd_ == nullptr) {
        return false;
    }

    // Subtle rounded corners matching Windows 10/11 desktop style.
    HRGN rgn = CreateRoundRectRgn(0, 0, barWidth_ + 1, barHeight_ + 1,
                                  ScalePx(12, dpi_), ScalePx(12, dpi_));
    if (rgn != nullptr) {
        SetWindowRgn(hwnd_, rgn, TRUE);
    }

    CreateFonts();
    return true;
}

void FloatingBarWindow::CreateFonts() {
    fontBengali_ = MakeBarFont(L"Nirmala UI", 9, FW_SEMIBOLD, dpi_);
    fontLatin_ = MakeBarFont(L"Segoe UI", 9, FW_SEMIBOLD, dpi_);
    fontSymbol_ = MakeBarFont(L"Segoe UI Symbol", 10, FW_NORMAL, dpi_);
}

void FloatingBarWindow::ReleaseResources() {
    auto deleteObj = [](auto& handle) {
        if (handle != nullptr) {
            DeleteObject(handle);
            handle = nullptr;
        }
    };
    deleteObj(fontBengali_);
    deleteObj(fontLatin_);
    deleteObj(fontSymbol_);
}

void FloatingBarWindow::SetVisible(bool visible) {
    visible_ = visible;
    if (hwnd_ != nullptr) {
        ShowWindow(hwnd_, visible ? SW_SHOWNOACTIVATE : SW_HIDE);
        if (visible) {
            BringToTopNoActivate();
            InvalidateRect(hwnd_, nullptr, FALSE);
        }
    }
}

bool FloatingBarWindow::IsVisible() const noexcept {
    return visible_ && hwnd_ != nullptr && IsWindowVisible(hwnd_) == TRUE;
}

HWND FloatingBarWindow::GetHandle() const noexcept {
    return hwnd_;
}

void FloatingBarWindow::SetActiveEngine(EngineId engineId) {
    activeEngine_ = engineId;
    if (hwnd_ != nullptr) {
        InvalidateRect(hwnd_, nullptr, FALSE);
    }
}

void FloatingBarWindow::SetTooltipText(const wchar_t* text) {
    if (text != nullptr) {
        wcsncpy_s(tooltip_, text, _TRUNCATE);
    }
}

void FloatingBarWindow::BringToTopNoActivate() {
    if (hwnd_ != nullptr) {
        SetWindowPos(
            hwnd_,
            HWND_TOPMOST,
            0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
}

void FloatingBarWindow::Destroy() {
    if (hwnd_ != nullptr) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    visible_ = false;
    ReleaseResources();
}

void FloatingBarWindow::ClampToWorkArea(int& x, int& y) const {
    RECT work{};
    if (!SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0)) {
        return;
    }
    const int minX = work.left + 4;
    const int minY = work.top + 4;
    const int maxX = std::max(minX, static_cast<int>(work.right) - barWidth_ - 4);
    const int maxY = std::max(minY, static_cast<int>(work.bottom) - barHeight_ - 4);
    x = std::clamp(x, minX, maxX);
    y = std::clamp(y, minY, maxY);
}

int FloatingBarWindow::HitTestZone(int x, int y) const noexcept {
    if (y < 0 || y > barHeight_ || x < 0 || x > barWidth_) {
        return ZONE_NONE;
    }
    const int zDragEnd = ScalePx(42, dpi_);
    const int zProvatEnd = ScalePx(104, dpi_);
    const int zBijoyEnd = ScalePx(166, dpi_);
    const int zEngEnd = ScalePx(218, dpi_);
    const int zSetEnd = ScalePx(250, dpi_);
    const int zTrayEnd = ScalePx(282, dpi_);

    if (x < zDragEnd) return ZONE_DRAG;
    if (x < zProvatEnd) return ZONE_PROVAT;
    if (x < zBijoyEnd) return ZONE_BIJOY;
    if (x < zEngEnd) return ZONE_ENGLISH;
    if (x < zSetEnd) return ZONE_SETTINGS;
    if (x < zTrayEnd) return ZONE_TASKBAR;
    return ZONE_EXIT;
}

void FloatingBarWindow::UpdateHover(int x, int y) {
    const int zone = HitTestZone(x, y);
    if (zone != hoveredZone_) {
        hoveredZone_ = zone;
        InvalidateRect(hwnd_, nullptr, FALSE);
    }
}

void FloatingBarWindow::HandleClick(int x, int y) {
    switch (HitTestZone(x, y)) {
        case ZONE_PROVAT:
            if (callbacks_.onSwitchEngine) callbacks_.onSwitchEngine(EngineId::ProvatFeri);
            break;
        case ZONE_BIJOY:
            if (callbacks_.onSwitchEngine) callbacks_.onSwitchEngine(EngineId::Bijoy52);
            break;
        case ZONE_ENGLISH:
            if (callbacks_.onSwitchEngine) callbacks_.onSwitchEngine(EngineId::English);
            break;
        case ZONE_SETTINGS:
            if (callbacks_.onOpenSettings) callbacks_.onOpenSettings();
            break;
        case ZONE_TASKBAR:
            if (callbacks_.onSwitchToTaskbar) callbacks_.onSwitchToTaskbar();
            break;
        case ZONE_EXIT:
            if (callbacks_.onRequestExit) callbacks_.onRequestExit();
            break;
        default:
            break;
    }
}

void FloatingBarWindow::PaintBar(HDC hdc) {
    RECT rc{0, 0, barWidth_, barHeight_};
    HBRUSH bgBrush = CreateSolidBrush(kBarBg);
    FillRect(hdc, &rc, bgBrush);
    DeleteObject(bgBrush);

    // Outer border
    HPEN borderPen = CreatePen(PS_SOLID, 1, kBarBorder);
    HGDIOBJ oldPen = SelectObject(hdc, borderPen);
    HGDIOBJ oldBrush = SelectObject(hdc, GetStockObject(NULL_BRUSH));
    RoundRect(hdc, 0, 0, barWidth_, barHeight_, ScalePx(12, dpi_), ScalePx(12, dpi_));
    SelectObject(hdc, oldBrush);
    SelectObject(hdc, oldPen);
    DeleteObject(borderPen);

    // Real PROBHAT FERI logo icon (drag grip area)
    if (logoIcon_ != nullptr) {
        const int iconSize = ScalePx(24, dpi_);
        const int iconX = ScalePx(10, dpi_);
        const int iconY = (barHeight_ - iconSize) / 2;
        DrawIconEx(hdc, iconX, iconY, logoIcon_, iconSize, iconSize, 0, nullptr, DI_NORMAL);
    }

    SetBkMode(hdc, TRANSPARENT);

    auto drawChip = [&](int zone, int left, int right, const wchar_t* label,
                        HFONT font, bool active, bool isExit) {
        RECT chip{
            ScalePx(left, dpi_),
            ScalePx(6, dpi_),
            ScalePx(right, dpi_),
            barHeight_ - ScalePx(6, dpi_)
        };
        COLORREF fill = kChipInactive;
        if (active) {
            fill = kChipActive;
        } else if (hoveredZone_ == zone) {
            fill = isExit ? kExitHover : kChipHover;
        }
        HBRUSH chipBrush = CreateSolidBrush(fill);
        HPEN chipPen = CreatePen(PS_SOLID, 1, active ? RGB(96, 165, 250) : fill);
        HGDIOBJ p = SelectObject(hdc, chipPen);
        HGDIOBJ b = SelectObject(hdc, chipBrush);
        RoundRect(hdc, chip.left, chip.top, chip.right, chip.bottom,
                  ScalePx(6, dpi_), ScalePx(6, dpi_));
        SelectObject(hdc, b);
        SelectObject(hdc, p);
        DeleteObject(chipBrush);
        DeleteObject(chipPen);

        SelectObject(hdc, font);
        SetTextColor(hdc, (active || hoveredZone_ == zone) ? kTextWhite : kTextMuted);
        DrawTextW(hdc, label, -1, &chip, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    };

    drawChip(ZONE_PROVAT, 46, 102, L"প্রভাত", fontBengali_,
             activeEngine_ == EngineId::ProvatFeri, false);
    drawChip(ZONE_BIJOY, 106, 162, L"বিজয়", fontBengali_,
             activeEngine_ == EngineId::Bijoy52, false);
    drawChip(ZONE_ENGLISH, 166, 214, L"EN", fontLatin_,
             activeEngine_ == EngineId::English, false);

    // Subtle divider between layout buttons and utility controls
    HPEN divPen = CreatePen(PS_SOLID, 1, kBarBorder);
    HGDIOBJ oldDiv = SelectObject(hdc, divPen);
    const int divX = ScalePx(220, dpi_);
    MoveToEx(hdc, divX, ScalePx(9, dpi_), nullptr);
    LineTo(hdc, divX, barHeight_ - ScalePx(9, dpi_));
    SelectObject(hdc, oldDiv);
    DeleteObject(divPen);

    drawChip(ZONE_SETTINGS, 226, 252, L"\u2699", fontSymbol_, false, false);
    drawChip(ZONE_TASKBAR, 256, 282, L"\u2014", fontSymbol_, false, false);
    drawChip(ZONE_EXIT, 286, 310, L"\u2715", fontSymbol_, false, true);
}

LRESULT CALLBACK FloatingBarWindow::WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    FloatingBarWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        const auto* cs = reinterpret_cast<const CREATESTRUCTW*>(lParam);
        self = static_cast<FloatingBarWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        if (self != nullptr) {
            self->hwnd_ = hwnd;
        }
    } else {
        self = reinterpret_cast<FloatingBarWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (self != nullptr) {
        return self->HandleMessage(msg, wParam, lParam);
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT FloatingBarWindow::HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_MOUSEACTIVATE:
            return MA_NOACTIVATE;  // Never steal focus from the target typing app.

        case WM_NCHITTEST: {
            POINT pt{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ScreenToClient(hwnd_, &pt);
            if (HitTestZone(pt.x, pt.y) == ZONE_DRAG) {
                return HTCAPTION;  // Smooth native Windows drag via logo area.
            }
            return HTCLIENT;
        }

        case WM_MOUSEMOVE: {
            if (!trackingMouse_) {
                TRACKMOUSEEVENT tme{};
                tme.cbSize = sizeof(tme);
                tme.dwFlags = TME_LEAVE;
                tme.hwndTrack = hwnd_;
                TrackMouseEvent(&tme);
                trackingMouse_ = true;
            }
            UpdateHover(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        }

        case WM_MOUSELEAVE:
            trackingMouse_ = false;
            hoveredZone_ = ZONE_NONE;
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;

        case WM_LBUTTONUP:
            HandleClick(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;

        case WM_EXITSIZEMOVE: {
            RECT rc{};
            if (GetWindowRect(hwnd_, &rc)) {
                int x = rc.left;
                int y = rc.top;
                ClampToWorkArea(x, y);
                if (x != rc.left || y != rc.top) {
                    SetWindowPos(hwnd_, HWND_TOPMOST, x, y, 0, 0,
                                 SWP_NOSIZE | SWP_NOACTIVATE);
                }
                if (callbacks_.onPositionChanged) {
                    callbacks_.onPositionChanged(x, y);
                }
            }
            return 0;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps{};
            HDC hdc = BeginPaint(hwnd_, &ps);
            PaintBar(hdc);
            EndPaint(hwnd_, &ps);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        default:
            return DefWindowProcW(hwnd_, msg, wParam, lParam);
    }
}

}  // namespace probhat_feri::ui

#endif  // _WIN32
