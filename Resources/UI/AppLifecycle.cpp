#include "AppLifecycle.h"

#include "AppViewModel.h"

namespace probhat_feri::ui {

AppLifecycle::AppLifecycle(AppViewModel& viewModel)
    : viewModel_(viewModel) {}

AppLifecycle::AppLifecycle(AppViewModel& viewModel, Hooks hooks)
    : viewModel_(viewModel), hooks_(std::move(hooks)) {}

LifecycleState AppLifecycle::GetState() const noexcept {
    return state_;
}

bool AppLifecycle::CanProcessInput() const noexcept {
    return state_ == LifecycleState::Ready;
}

settings::InterfaceMode AppLifecycle::GetActiveInterfaceMode() const noexcept {
    return activeMode_;
}

bool AppLifecycle::IsFloatingBarActive() const noexcept {
    return floatingBarVisible_;
}

bool AppLifecycle::IsTaskbarActive() const noexcept {
    return taskbarIconVisible_;
}

bool AppLifecycle::IsSettingsWindowOpen() const noexcept {
    return settingsWindowOpen_;
}

Status AppLifecycle::Start(const std::string& preferencesPath) {
    if (state_ == LifecycleState::Ready) {
        return Status::Ok();  // Guard against duplicate start calls.
    }
    state_ = LifecycleState::Starting;
    floatingBarVisible_ = false;
    taskbarIconVisible_ = false;
    settingsWindowOpen_ = false;  // Section 13.1: never auto-open the large Main/Settings window.

    // Load saved preferences (missing file cleanly leaves defaults, including FloatingBar mode).
    (void)viewModel_.LoadPreferences(preferencesPath);
    (void)viewModel_.RefreshFonts();

    if (hooks_.initController) {
        const Status s = hooks_.initController();
        if (!s.IsOk()) {
            state_ = LifecycleState::Failed;
            return s;
        }
    }

    if (hooks_.initEngineManager) {
        const Status s = hooks_.initEngineManager();
        if (!s.IsOk()) {
            state_ = LifecycleState::Failed;
            return s;
        }
    }

    if (hooks_.activateTsfIntegration) {
        const Status s = hooks_.activateTsfIntegration();
        if (!s.IsOk()) {
            state_ = LifecycleState::Failed;
            return s;
        }
    }

    const EngineId selectedEngine = viewModel_.GetActiveEngineId();
    if (hooks_.prepareSelectedEngine) {
        const Status s = hooks_.prepareSelectedEngine(selectedEngine);
        if (!s.IsOk()) {
            state_ = LifecycleState::Failed;
            return s;
        }
    }

    const settings::InterfaceMode savedMode = viewModel_.GetSettings().GetGeneral().interfaceMode;
    activeMode_ = savedMode;
    floatingBarVisible_ = (savedMode == settings::InterfaceMode::FloatingBar);
    taskbarIconVisible_ = (savedMode == settings::InterfaceMode::Taskbar);

    if (hooks_.applyInterfaceMode) {
        hooks_.applyInterfaceMode(savedMode);
    }

    state_ = LifecycleState::Ready;
    return Status::Ok();
}

Status AppLifecycle::SetInterfaceMode(
    settings::InterfaceMode mode,
    bool persist,
    const std::string& preferencesPath) {
    if (mode != settings::InterfaceMode::FloatingBar &&
        mode != settings::InterfaceMode::Taskbar) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Unsupported interface mode.");
    }

    const Status status = viewModel_.SetInterfaceMode(mode);
    if (!status.IsOk()) {
        return status;
    }

    // Strict mutual exclusivity: never activate Floating Bar and Taskbar at the same time.
    activeMode_ = mode;
    if (state_ == LifecycleState::Ready) {
        floatingBarVisible_ = (mode == settings::InterfaceMode::FloatingBar);
        taskbarIconVisible_ = (mode == settings::InterfaceMode::Taskbar);
        if (hooks_.applyInterfaceMode) {
            hooks_.applyInterfaceMode(mode);
        }
    }

    if (persist) {
        const Status saveStatus = viewModel_.SavePreferences(preferencesPath);
        if (!saveStatus.IsOk()) {
            return saveStatus;
        }
    }
    return Status::Ok();
}

void AppLifecycle::SetSettingsWindowOpen(bool open) noexcept {
    // Deliberately does NOT alter state_, activeMode_, floatingBarVisible_, or taskbarIconVisible_.
    settingsWindowOpen_ = open;
}

void AppLifecycle::Shutdown(bool persist, const std::string& preferencesPath) {
    if (state_ == LifecycleState::Stopped || state_ == LifecycleState::Stopping) {
        return;
    }
    state_ = LifecycleState::Stopping;

    if (persist) {
        (void)viewModel_.SavePreferences(preferencesPath);
    }

    floatingBarVisible_ = false;
    taskbarIconVisible_ = false;
    settingsWindowOpen_ = false;

    if (hooks_.shutdownController) {
        hooks_.shutdownController();
    }

    state_ = LifecycleState::Stopped;
}

}  // namespace probhat_feri::ui
