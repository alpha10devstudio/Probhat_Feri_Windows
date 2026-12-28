#include "AppViewModel.h"

namespace probhat_feri::ui {

AppViewModel::AppViewModel() {
    activeEngine_ = settings_.GetLayout().defaultActiveEngine;
    SetStatus(StatusSeverity::Info, std::string(GetStrings().statusReady));
}

UiTab AppViewModel::GetActiveTab() const noexcept {
    return activeTab_;
}

void AppViewModel::SetActiveTab(UiTab tab) noexcept {
    activeTab_ = tab;
}

const UiStrings& AppViewModel::GetStrings() const noexcept {
    return GetUiStrings(settings_.GetGeneral().uiLanguage);
}

const UiStatusBanner& AppViewModel::GetStatusBanner() const noexcept {
    return status_;
}

EngineId AppViewModel::GetActiveEngineId() const noexcept {
    return activeEngine_;
}

Status AppViewModel::SwitchLayout(EngineId engineId) {
    if (!settings_.GetLayout().IsEngineEnabled(engineId)) {
        SetStatus(StatusSeverity::Warning, std::string(GetStrings().statusCannotSwitchDisabled));
        return Status::MakeError(
            StatusCode::InvalidArgument, "Cannot switch to a disabled input layout.");
    }
    activeEngine_ = engineId;
    SetStatus(StatusSeverity::Success, std::string(GetStrings().statusLayoutSwitched));
    return Status::Ok();
}

std::vector<LayoutCardView> AppViewModel::GetLayoutCards() const {
    static constexpr EngineId kEngines[] = {
        EngineId::ProvatFeri,
        EngineId::Bijoy52,
        EngineId::English
    };

    std::vector<LayoutCardView> cards;
    cards.reserve(3);
    for (EngineId id : kEngines) {
        LayoutCardView card;
        card.engineId = id;
        card.englishName = std::string(EngineIdToEnglishName(id));
        card.displayNameUtf16 = std::u16string(EngineIdToDisplayNameUtf16(id));
        card.shortcutText = settings_.GetHotkeys().GetBinding(id).displayText;
        card.selectedFont = settings_.GetFonts().GetFontForEngine(id);
        card.resolvedPreviewFont = fonts_.ResolvePreviewFont(id);
        card.enabled = settings_.GetLayout().IsEngineEnabled(id);
        card.active = (id == activeEngine_);
        cards.push_back(std::move(card));
    }
    return cards;
}

EngineFontPreviewView AppViewModel::GetFontPreview(EngineId engineId) const {
    const auto pref = fonts_.GetPreference(engineId);
    const auto& str = GetStrings();

    EngineFontPreviewView view;
    view.engineId = engineId;
    view.defaultFont = pref.defaultFontFamily;
    view.selectedFont = settings_.GetFonts().GetFontForEngine(engineId);
    view.resolvedPreviewFont = fonts_.ResolvePreviewFont(engineId);
    view.sampleUtf16 = pref.previewSampleUtf16;
    view.licenseStatus = fonts::FontScanner::LookupLicenseStatus(view.selectedFont);
    view.availableFonts = fonts_.GetAvailableFontsForEngine(engineId);

    if (fonts::FontScanner::EqualsIgnoreCase(view.selectedFont, "SutonnyMJ")) {
        view.licenseNotice = std::string(str.sutonnyLicenseWarning);
    } else if (fonts::FontScanner::EqualsIgnoreCase(view.selectedFont, "Nikosh")) {
        view.licenseNotice = std::string(str.nikoshLicenseNote);
    } else if (view.licenseStatus == FontLicenseStatus::VerifiedRedistributable) {
        view.licenseNotice = std::string(str.fontVerifiedNotBundledNote);
    } else {
        view.licenseNotice = std::string(str.windowsFontScopeNote);
    }

    return view;
}

AppInfoView AppViewModel::GetAppInfo() const {
    const auto& str = GetStrings();
    AppInfoView info;
    info.architectureSummary = std::string(str.aboutArchitectureNote);
    info.fontPolicySummary = std::string(str.aboutFontPolicyNote);
    info.bijoyAnsiNote = std::string(str.bijoyAnsiTableNote);
    info.fontBinariesBundled = true;
    return info;
}

Status AppViewModel::SetEngineFont(EngineId engineId, const std::string& familyName) {
    Status status = settings_.SetEngineFont(engineId, familyName);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }
    status = fonts_.SetSelectedFont(engineId, familyName);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }
    SetStatus(StatusSeverity::Success, familyName);
    return Status::Ok();
}

Status AppViewModel::RestoreEngineDefaultFont(EngineId engineId) {
    Status status = fonts_.RestoreDefaultFont(engineId);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }
    const std::string restored = fonts_.GetPreference(engineId).selectedFontFamily;
    status = settings_.SetEngineFont(engineId, restored);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }
    SetStatus(StatusSeverity::Success, std::string(GetStrings().statusResetDone));
    return Status::Ok();
}

Status AppViewModel::RefreshFonts() {
    const Status status = fonts_.RefreshFontList();
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Warning, status.message);
        return status;
    }
    SetStatus(StatusSeverity::Success, std::string(GetStrings().statusFontsRefreshed));
    return status;
}

Status AppViewModel::UpdateGeneralSettings(const settings::GeneralSettings& general) {
    const Status status = settings_.SetGeneral(general);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }
    SetStatus(StatusSeverity::Success, std::string(GetStrings().statusReady));
    return status;
}

Status AppViewModel::SetUiLanguage(const std::string& languageCode) {
    auto general = settings_.GetGeneral();
    general.uiLanguage = languageCode;
    return UpdateGeneralSettings(general);
}

Status AppViewModel::SetInterfaceMode(settings::InterfaceMode mode) {
    auto general = settings_.GetGeneral();
    general.interfaceMode = mode;
    const Status status = settings_.SetGeneral(general);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }
    SetStatus(
        StatusSeverity::Success,
        std::string(mode == settings::InterfaceMode::Taskbar
                        ? GetStrings().statusModeTaskbar
                        : GetStrings().statusModeFloating));
    return Status::Ok();
}

Status AppViewModel::SetFloatingBarPosition(int x, int y) {
    auto general = settings_.GetGeneral();
    general.floatingBarX = x;
    general.floatingBarY = y;
    const Status status = settings_.SetGeneral(general);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
    }
    return status;
}

Status AppViewModel::SetLaunchOnStartup(
    bool enabled,
    settings::StartupManager* startupManager,
    const std::string& exePath) {
    settings::StartupManager localManager;
    settings::StartupManager& mgr = (startupManager != nullptr) ? *startupManager : localManager;

    const Status osStatus = mgr.SetAutoStartEnabled(enabled, exePath);
    if (!osStatus.IsOk()) {
        SetStatus(
            StatusSeverity::Error,
            std::string(GetStrings().statusAutoStartFailed) + " (" + osStatus.message + ")");
        return osStatus;
    }

    auto general = settings_.GetGeneral();
    general.launchOnStartup = enabled;
    const Status status = settings_.SetGeneral(general);
    if (!status.IsOk()) {
        // Best-effort rollback of registry entry if preference update failed.
        (void)mgr.SetAutoStartEnabled(!enabled, exePath);
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }

    SetStatus(
        StatusSeverity::Success,
        std::string(enabled ? GetStrings().statusAutoStartEnabled
                            : GetStrings().statusAutoStartDisabled));
    return Status::Ok();
}

Status AppViewModel::SetDefaultActiveEngine(EngineId engineId) {
    auto layout = settings_.GetLayout();
    layout.defaultActiveEngine = engineId;
    const Status status = settings_.SetLayout(layout);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
    }
    return status;
}

Status AppViewModel::SetEngineEnabled(EngineId engineId, bool enabled) {
    auto layout = settings_.GetLayout();
    switch (engineId) {
        case EngineId::ProvatFeri:
            layout.provatFeriEnabled = enabled;
            break;
        case EngineId::Bijoy52:
            layout.bijoy52Enabled = enabled;
            break;
        case EngineId::English:
            layout.englishEnabled = enabled;
            break;
        case EngineId::None:
        default:
            return Status::MakeError(StatusCode::InvalidArgument, "Invalid engine id.");
    }

    const Status status = settings_.SetLayout(layout);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }
    if (!enabled && activeEngine_ == engineId) {
        activeEngine_ = layout.defaultActiveEngine;
    }
    return Status::Ok();
}

Status AppViewModel::SetBijoyOutputMode(bijoy::BijoyOutputMode mode) {
    auto layout = settings_.GetLayout();
    layout.bijoyOutputMode = mode;
    const Status status = settings_.SetLayout(layout);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }
    if (mode == bijoy::BijoyOutputMode::ClassicAnsi) {
        SetStatus(StatusSeverity::Warning, std::string(GetStrings().bijoyAnsiTableNote));
    } else {
        SetStatus(StatusSeverity::Success, std::string(GetStrings().bijoyModeUnicode));
    }
    return Status::Ok();
}

Status AppViewModel::SetEnglishPassThroughMode(bool enabled) {
    auto layout = settings_.GetLayout();
    layout.englishPassThroughMode = enabled;
    const Status status = settings_.SetLayout(layout);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
    }
    return status;
}

Status AppViewModel::UpdateHotkey(EngineId engineId,
                                  ModifierFlags modifiers,
                                  std::uint32_t virtualKey) {
    HotkeyBinding binding;
    binding.targetEngine = engineId;
    binding.modifiers = modifiers;
    binding.virtualKey = virtualKey;
    binding.displayText = settings::HotkeySettings::FormatDisplayText(modifiers, virtualKey);

    const Status status = settings_.SetHotkeyBinding(binding);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }
    SetStatus(StatusSeverity::Success, std::string(GetStrings().statusShortcutApplied));
    return Status::Ok();
}

Status AppViewModel::ResetSection(settings::SettingsSection section) {
    const Status status = settings_.ResetSectionToDefaults(section);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }
    if (section == settings::SettingsSection::Fonts ||
        section == settings::SettingsSection::All) {
        (void)settings_.GetFonts().ApplyToFontManager(fonts_);
    }
    if (section == settings::SettingsSection::Layout ||
        section == settings::SettingsSection::All) {
        activeEngine_ = settings_.GetLayout().defaultActiveEngine;
    }
    SetStatus(StatusSeverity::Success, std::string(GetStrings().statusResetDone));
    return Status::Ok();
}

Status AppViewModel::ResetAll() {
    return ResetSection(settings::SettingsSection::All);
}

Status AppViewModel::LoadPreferences(const std::string& filePath) {
    const Status status = filePath.empty()
                              ? settings_.LoadDefault()
                              : settings_.LoadFromFile(filePath);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Warning, status.message);
        return status;
    }
    (void)settings_.GetFonts().ApplyToFontManager(fonts_);
    if (!settings_.GetLayout().IsEngineEnabled(activeEngine_)) {
        activeEngine_ = settings_.GetLayout().defaultActiveEngine;
    }
    SetStatus(StatusSeverity::Success, std::string(GetStrings().statusLoaded));
    return Status::Ok();
}

Status AppViewModel::SavePreferences(const std::string& filePath) {
    const Status status = filePath.empty()
                              ? settings_.SaveDefault()
                              : settings_.SaveToFile(filePath);
    if (!status.IsOk()) {
        SetStatus(StatusSeverity::Error, status.message);
        return status;
    }
    SetStatus(StatusSeverity::Success, std::string(GetStrings().statusSaved));
    return Status::Ok();
}

settings::SettingsController& AppViewModel::GetSettings() noexcept {
    return settings_;
}

const settings::SettingsController& AppViewModel::GetSettings() const noexcept {
    return settings_;
}

fonts::FontController& AppViewModel::GetFonts() noexcept {
    return fonts_;
}

const fonts::FontController& AppViewModel::GetFonts() const noexcept {
    return fonts_;
}

void AppViewModel::SetStatus(StatusSeverity severity, std::string message) {
    status_.severity = severity;
    status_.message = std::move(message);
}

}  // namespace probhat_feri::ui
