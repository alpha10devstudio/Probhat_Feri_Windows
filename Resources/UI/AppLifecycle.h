#pragma once

#include "CommonTypes.h"
#include "GeneralSettings.h"

#include <cstdint>
#include <functional>
#include <string>

namespace probhat_feri::ui {

class AppViewModel;

// Explicit application startup & shutdown lifecycle states (Section 13.5).
enum class LifecycleState : std::uint8_t {
    Stopped = 0,
    Starting = 1,
    Ready = 2,
    Stopping = 3,
    Failed = 4
};

// Coordinates ordered startup, strictly mutually exclusive InterfaceMode
// (Floating Bar vs Taskbar), safe Settings window close behavior, and
// clean shutdown without ever allowing incomplete input processing.
class AppLifecycle {
public:
    struct Hooks {
        std::function<Status()> initController;
        std::function<Status()> initEngineManager;
        std::function<Status()> activateTsfIntegration;
        std::function<Status(EngineId)> prepareSelectedEngine;
        std::function<void(settings::InterfaceMode)> applyInterfaceMode;
        std::function<void()> shutdownController;
    };

    explicit AppLifecycle(AppViewModel& viewModel);
    AppLifecycle(AppViewModel& viewModel, Hooks hooks);

    [[nodiscard]] LifecycleState GetState() const noexcept;
    [[nodiscard]] bool CanProcessInput() const noexcept;

    [[nodiscard]] settings::InterfaceMode GetActiveInterfaceMode() const noexcept;
    [[nodiscard]] bool IsFloatingBarActive() const noexcept;
    [[nodiscard]] bool IsTaskbarActive() const noexcept;
    [[nodiscard]] bool IsSettingsWindowOpen() const noexcept;

    // Ordered startup sequence (Section 13.1):
    // 1. Load preferences (defaults to FloatingBar on first run)
    // 2. Init Main Controller
    // 3. Init Engine Manager & input service
    // 4. Activate Windows TSF integration
    // 5. Prepare selected input engine
    // 6. Launch saved Interface Mode (FloatingBar OR Taskbar, never both)
    [[nodiscard]] Status Start(const std::string& preferencesPath = {});

    // Switches active Interface Mode with strict mutual exclusivity and saves preference.
    [[nodiscard]] Status SetInterfaceMode(
        settings::InterfaceMode mode,
        bool persist = true,
        const std::string& preferencesPath = {});

    // Opening/closing the Settings window never stops the background controller or active mode.
    void SetSettingsWindowOpen(bool open) noexcept;

    // Clean full shutdown (called only after user Exit Confirmation).
    void Shutdown(bool persist = true, const std::string& preferencesPath = {});

private:
    AppViewModel& viewModel_;
    Hooks hooks_;
    LifecycleState state_ = LifecycleState::Stopped;
    settings::InterfaceMode activeMode_ = settings::InterfaceMode::FloatingBar;
    bool floatingBarVisible_ = false;
    bool taskbarIconVisible_ = false;
    bool settingsWindowOpen_ = false;
};

}  // namespace probhat_feri::ui
