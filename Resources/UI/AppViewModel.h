#pragma once

#include "CommonTypes.h"
#include "FontController.h"
#include "SettingsController.h"
#include "StartupManager.h"
#include "UiStrings.h"

#include <cstdint>
#include <string>
#include <vector>

namespace probhat_feri::ui {

enum class UiTab : std::uint8_t {
    Overview = 0,
    Fonts = 1,
    General = 2,
    Shortcuts = 3,
    About = 4
};

enum class StatusSeverity : std::uint8_t {
    Info = 0,
    Success = 1,
    Warning = 2,
    Error = 3
};

struct UiStatusBanner {
    StatusSeverity severity = StatusSeverity::Info;
    std::string message;
};

struct LayoutCardView {
    EngineId engineId = EngineId::None;
    std::string englishName;
    std::u16string displayNameUtf16;
    std::string shortcutText;
    std::string selectedFont;
    std::string resolvedPreviewFont;
    bool enabled = true;
    bool active = false;
};

struct EngineFontPreviewView {
    EngineId engineId = EngineId::None;
    std::string defaultFont;
    std::string selectedFont;
    std::string resolvedPreviewFont;
    std::u16string sampleUtf16;
    FontLicenseStatus licenseStatus = FontLicenseStatus::Unknown;
    std::string licenseNotice;
    std::vector<FontDescriptor> availableFonts;
};

struct AppInfoView {
    std::string productName = "PROBHAT FERI";
    std::string version = "0.1.0";
    std::string platform = "Windows 10 / 11 (x64, C++20, TSF)";
    std::string architectureSummary;
    std::string fontPolicySummary;
    std::string bijoyAnsiNote;
    bool fontBinariesBundled = false;
};

// OS-independent presentation model for the Phase 10 Windows desktop UI.
// Keeps UI state cleanly separated from all three typing engines and TSF COM code.
class AppViewModel {
public:
    AppViewModel();

    [[nodiscard]] UiTab GetActiveTab() const noexcept;
    void SetActiveTab(UiTab tab) noexcept;

    [[nodiscard]] const UiStrings& GetStrings() const noexcept;
    [[nodiscard]] const UiStatusBanner& GetStatusBanner() const noexcept;

    [[nodiscard]] EngineId GetActiveEngineId() const noexcept;
    Status SwitchLayout(EngineId engineId);

    [[nodiscard]] std::vector<LayoutCardView> GetLayoutCards() const;
    [[nodiscard]] EngineFontPreviewView GetFontPreview(EngineId engineId) const;
    [[nodiscard]] AppInfoView GetAppInfo() const;

    Status SetEngineFont(EngineId engineId, const std::string& familyName);
    Status RestoreEngineDefaultFont(EngineId engineId);
    Status RefreshFonts();

    Status UpdateGeneralSettings(const settings::GeneralSettings& general);
    Status SetUiLanguage(const std::string& languageCode);
    Status SetInterfaceMode(settings::InterfaceMode mode);
    Status SetFloatingBarPosition(int x, int y);
    Status SetLaunchOnStartup(
        bool enabled,
        settings::StartupManager* startupManager = nullptr,
        const std::string& exePath = {});
    Status SetDefaultActiveEngine(EngineId engineId);
    Status SetEngineEnabled(EngineId engineId, bool enabled);
    Status SetBijoyOutputMode(bijoy::BijoyOutputMode mode);
    Status SetEnglishPassThroughMode(bool enabled);

    Status UpdateHotkey(
        EngineId engineId,
        ModifierFlags modifiers,
        std::uint32_t virtualKey);

    Status ResetSection(settings::SettingsSection section);
    Status ResetAll();

    Status LoadPreferences(const std::string& filePath = {});
    Status SavePreferences(const std::string& filePath = {});

    [[nodiscard]] settings::SettingsController& GetSettings() noexcept;
    [[nodiscard]] const settings::SettingsController& GetSettings() const noexcept;

    [[nodiscard]] fonts::FontController& GetFonts() noexcept;
    [[nodiscard]] const fonts::FontController& GetFonts() const noexcept;

private:
    void SetStatus(StatusSeverity severity, std::string message);

    UiTab activeTab_ = UiTab::Overview;
    EngineId activeEngine_ = EngineId::English;
    settings::SettingsController settings_;
    fonts::FontController fonts_;
    UiStatusBanner status_;
};

}  // namespace probhat_feri::ui
