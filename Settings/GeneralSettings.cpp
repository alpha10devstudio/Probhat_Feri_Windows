#include "GeneralSettings.h"

namespace probhat_feri::settings {

const char* InterfaceModeToKey(InterfaceMode mode) noexcept {
    switch (mode) {
        case InterfaceMode::FloatingBar:
            return "floating_bar";
        case InterfaceMode::Taskbar:
            return "taskbar";
    }
    return "floating_bar";
}

bool ParseInterfaceMode(std::string_view key, InterfaceMode& outMode) noexcept {
    if (key == "floating_bar") {
        outMode = InterfaceMode::FloatingBar;
        return true;
    }
    if (key == "taskbar") {
        outMode = InterfaceMode::Taskbar;
        return true;
    }
    return false;
}

GeneralSettings GeneralSettings::CreateDefault() {
    return GeneralSettings{};
}

Status GeneralSettings::Validate() const {
    if (uiLanguage != "bn-BD" && uiLanguage != "en-US") {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "UI language must be either 'bn-BD' or 'en-US'.");
    }
    if (interfaceMode != InterfaceMode::FloatingBar &&
        interfaceMode != InterfaceMode::Taskbar) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Interface mode must be either FloatingBar or Taskbar.");
    }
    if (floatingBarX < -32768 || floatingBarX > 32768 ||
        floatingBarY < -32768 || floatingBarY > 32768) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Floating bar coordinates are out of valid screen bounds.");
    }
    return Status::Ok();
}

}  // namespace probhat_feri::settings
