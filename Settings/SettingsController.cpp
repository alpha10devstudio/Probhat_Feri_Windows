#include "SettingsController.h"

namespace probhat_feri::settings {

const UserPreferences& SettingsController::GetPreferences() const noexcept {
    return preferences_;
}

const GeneralSettings& SettingsController::GetGeneral() const noexcept {
    return preferences_.general;
}

const LayoutSettings& SettingsController::GetLayout() const noexcept {
    return preferences_.layout;
}

const FontSettings& SettingsController::GetFonts() const noexcept {
    return preferences_.fonts;
}

const HotkeySettings& SettingsController::GetHotkeys() const noexcept {
    return preferences_.hotkeys;
}

bool SettingsController::IsDirty() const noexcept {
    return dirty_;
}

void SettingsController::MarkClean() noexcept {
    dirty_ = false;
}

Status SettingsController::SetGeneral(const GeneralSettings& general) {
    const Status valid = general.Validate();
    if (!valid.IsOk()) {
        return valid;
    }
    if (preferences_.general != general) {
        preferences_.general = general;
        dirty_ = true;
    }
    return Status::Ok();
}

Status SettingsController::SetLayout(const LayoutSettings& layout) {
    const Status valid = layout.Validate();
    if (!valid.IsOk()) {
        return valid;
    }
    if (preferences_.layout != layout) {
        preferences_.layout = layout;
        dirty_ = true;
    }
    return Status::Ok();
}

Status SettingsController::SetFonts(const FontSettings& fonts) {
    const Status valid = fonts.Validate();
    if (!valid.IsOk()) {
        return valid;
    }
    if (preferences_.fonts != fonts) {
        preferences_.fonts = fonts;
        dirty_ = true;
    }
    return Status::Ok();
}

Status SettingsController::SetEngineFont(EngineId engineId, const std::string& familyName) {
    FontSettings candidate = preferences_.fonts;
    const Status status = candidate.SetFontForEngine(engineId, familyName);
    if (!status.IsOk()) {
        return status;
    }
    return SetFonts(candidate);
}

Status SettingsController::SetHotkeys(const HotkeySettings& hotkeys) {
    const Status valid = hotkeys.Validate();
    if (!valid.IsOk()) {
        return valid;
    }
    if (preferences_.hotkeys != hotkeys) {
        preferences_.hotkeys = hotkeys;
        dirty_ = true;
    }
    return Status::Ok();
}

Status SettingsController::SetHotkeyBinding(const HotkeyBinding& binding) {
    HotkeySettings candidate = preferences_.hotkeys;
    const Status status = candidate.SetBinding(binding);
    if (!status.IsOk()) {
        return status;
    }
    return SetHotkeys(candidate);
}

Status SettingsController::ResetSectionToDefaults(SettingsSection section) {
    switch (section) {
        case SettingsSection::General:
            preferences_.general = GeneralSettings::CreateDefault();
            break;
        case SettingsSection::Layout:
            preferences_.layout = LayoutSettings::CreateDefault();
            break;
        case SettingsSection::Fonts:
            preferences_.fonts = FontSettings::CreateDefault();
            break;
        case SettingsSection::Hotkeys:
            preferences_.hotkeys = HotkeySettings::CreateDefault();
            break;
        case SettingsSection::All:
            preferences_ = UserPreferences::CreateDefault();
            break;
        default:
            return Status::MakeError(
                StatusCode::InvalidArgument, "Unknown settings section.");
    }
    dirty_ = true;
    return Status::Ok();
}

Status SettingsController::ResetAllToDefaults() {
    return ResetSectionToDefaults(SettingsSection::All);
}

Status SettingsController::Validate() const {
    return preferences_.Validate();
}

Status SettingsController::LoadFromFile(const std::string& filePath) {
    UserPreferences loaded;
    const Status status = UserPreferences::LoadFromFile(filePath, loaded);
    if (!status.IsOk()) {
        return status;
    }
    preferences_ = std::move(loaded);
    dirty_ = false;
    return Status::Ok();
}

Status SettingsController::SaveToFile(const std::string& filePath) {
    const Status status = preferences_.SaveToFile(filePath);
    if (status.IsOk()) {
        dirty_ = false;
    }
    return status;
}

Status SettingsController::LoadDefault() {
    return LoadFromFile(UserPreferences::GetDefaultFilePath());
}

Status SettingsController::SaveDefault() {
    return SaveToFile(UserPreferences::GetDefaultFilePath());
}

Status SettingsController::ApplyToRuntime(fonts::FontController& fontManager,
                                          HotkeyManager& hotkeyManager) const {
    const Status valid = Validate();
    if (!valid.IsOk()) {
        return valid;
    }
    Status status = preferences_.fonts.ApplyToFontManager(fontManager);
    if (!status.IsOk()) {
        return status;
    }
    return preferences_.hotkeys.ApplyToHotkeyManager(hotkeyManager);
}

void SettingsController::CaptureFromRuntime(const fonts::FontController& fontManager,
                                            const HotkeyManager& hotkeyManager) {
    preferences_.fonts.CaptureFromFontManager(fontManager);
    preferences_.hotkeys.CaptureFromHotkeyManager(hotkeyManager);
    dirty_ = true;
}

}  // namespace probhat_feri::settings
