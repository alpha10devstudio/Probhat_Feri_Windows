#pragma once

#include "CommonTypes.h"
#include "HotkeyManager.h"

#include <cstdint>
#include <map>

#ifdef _WIN32
#include <windows.h>
#endif

namespace probhat_feri::ime {

// Win32 RegisterHotKey / UnregisterHotKey backend implementing IHotkeyBackend.
// Never silently overrides an occupied OS shortcut; reports StatusCode::Conflict
// on ERROR_HOTKEY_ALREADY_REGISTERED. Portable modifier/ID helpers stay testable
// on all platforms.
class Win32HotkeyBackend final : public IHotkeyBackend {
public:
    static constexpr int kHotkeyIdProvatFeri = 0x5046;  // "PF"
    static constexpr int kHotkeyIdBijoy52 = 0x4235;     // "B5"
    static constexpr int kHotkeyIdEnglish = 0x454E;     // "EN"

    Win32HotkeyBackend() = default;
    ~Win32HotkeyBackend() override;

    Win32HotkeyBackend(const Win32HotkeyBackend&) = delete;
    Win32HotkeyBackend& operator=(const Win32HotkeyBackend&) = delete;

#ifdef _WIN32
    void SetTargetWindow(HWND hwnd) noexcept;
    [[nodiscard]] HWND GetTargetWindow() const noexcept;
#endif

    [[nodiscard]] Status RegisterSystemHotkey(const HotkeyBinding& binding) override;
    void UnregisterSystemHotkey(EngineId targetEngine) override;
    void UnregisterAll() noexcept;

    [[nodiscard]] bool IsRegistered(EngineId targetEngine) const noexcept;

    // Portable helpers matching Windows MOD_* constants (MOD_ALT=0x1, MOD_CONTROL=0x2,
    // MOD_SHIFT=0x4, MOD_WIN=0x8, MOD_NOREPEAT=0x4000).
    [[nodiscard]] static std::uint32_t ToWin32Modifiers(ModifierFlags flags,
                                                        bool noRepeat = true) noexcept;
    [[nodiscard]] static int GetWin32HotkeyId(EngineId targetEngine) noexcept;
    [[nodiscard]] static EngineId EngineIdFromWin32HotkeyId(int hotkeyId) noexcept;

private:
#ifdef _WIN32
    HWND targetWindow_ = nullptr;
#endif
    std::map<EngineId, int> registeredIds_;
};

}  // namespace probhat_feri::ime
