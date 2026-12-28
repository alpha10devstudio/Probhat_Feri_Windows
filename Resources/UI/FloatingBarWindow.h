#pragma once

#include "CommonTypes.h"

#ifdef _WIN32
#include <windows.h>

#include <functional>

namespace probhat_feri::ui {

// Compact, draggable, always-on-top, non-activating Floating Bar for desktop startup mode.
// Uses WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW | WS_EX_TOPMOST so clicking layout controls
// never steals keyboard focus from Notepad, Word, or web browsers.
class FloatingBarWindow {
public:
    struct Callbacks {
        std::function<void(EngineId)> onSwitchEngine;
        std::function<void()> onOpenSettings;
        std::function<void()> onSwitchToTaskbar;
        std::function<void()> onRequestExit;
        std::function<void(int, int)> onPositionChanged;
    };

    explicit FloatingBarWindow(Callbacks callbacks);
    ~FloatingBarWindow();

    FloatingBarWindow(const FloatingBarWindow&) = delete;
    FloatingBarWindow& operator=(const FloatingBarWindow&) = delete;

    [[nodiscard]] bool Create(
        HINSTANCE hInstance,
        HICON logoIcon,
        int savedX,
        int savedY);

    void SetVisible(bool visible);
    [[nodiscard]] bool IsVisible() const noexcept;
    [[nodiscard]] HWND GetHandle() const noexcept;

    void SetActiveEngine(EngineId engineId);
    void SetTooltipText(const wchar_t* text);
    void BringToTopNoActivate();
    void Destroy();

private:
    static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
    LRESULT HandleMessage(UINT msg, WPARAM wParam, LPARAM lParam);

    void PaintBar(HDC hdc);
    void HandleClick(int x, int y);
    void UpdateHover(int x, int y);
    void ClampToWorkArea(int& x, int& y) const;
    int HitTestZone(int x, int y) const noexcept;
    void CreateFonts();
    void ReleaseResources();

    Callbacks callbacks_;
    HINSTANCE hInstance_ = nullptr;
    HWND hwnd_ = nullptr;
    HICON logoIcon_ = nullptr;
    UINT dpi_ = 96;

    HFONT fontBengali_ = nullptr;
    HFONT fontLatin_ = nullptr;
    HFONT fontSymbol_ = nullptr;

    EngineId activeEngine_ = EngineId::English;
    int hoveredZone_ = -1;
    bool trackingMouse_ = false;
    bool visible_ = false;
    int barWidth_ = 300;
    int barHeight_ = 40;
    wchar_t tooltip_[128] = L"PROBHAT FERI";
};

}  // namespace probhat_feri::ui

#endif  // _WIN32
