#include "AppViewModel.h"

#include <filesystem>
#include <iostream>
#include <string>

namespace {

int gFailures = 0;

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++gFailures;
    }
}

using probhat_feri::EngineId;
using probhat_feri::FontLicenseStatus;
using probhat_feri::ModifierFlags;
using probhat_feri::StatusCode;
using probhat_feri::bijoy::BijoyOutputMode;
using probhat_feri::settings::SettingsSection;
using probhat_feri::ui::AppViewModel;
using probhat_feri::ui::StatusSeverity;
using probhat_feri::ui::UiTab;

void TestLocalizationAndTabs() {
    AppViewModel vm;
    Expect(vm.GetActiveTab() == UiTab::Overview, "Initial tab must be Overview.");
    Expect(vm.GetStrings().appTitle == "প্রভাতফেরী", "Default UI language must be Bengali.");

    Expect(vm.SetUiLanguage("en-US").IsOk(), "Switching UI language to en-US must succeed.");
    Expect(vm.GetStrings().appTitle == "PROBHAT FERI", "UI title must switch to English.");

    Expect(vm.SetUiLanguage("fr-FR").code == StatusCode::InvalidArgument,
           "Unsupported UI language must be rejected.");
    Expect(vm.GetStrings().appTitle == "PROBHAT FERI",
           "Rejected language switch must keep current en-US strings.");

    vm.SetActiveTab(UiTab::Fonts);
    Expect(vm.GetActiveTab() == UiTab::Fonts, "Active tab must update to Fonts.");
}

void TestLayoutSwitchingAndCards() {
    AppViewModel vm;
    Expect(vm.GetActiveEngineId() == EngineId::English, "Initial active layout must be English.");

    Expect(vm.SwitchLayout(EngineId::ProvatFeri).IsOk(), "Switch to PROBHAT FERI must succeed.");
    Expect(vm.GetActiveEngineId() == EngineId::ProvatFeri, "Active layout must be PROBHAT FERI.");

    const auto cards = vm.GetLayoutCards();
    Expect(cards.size() == 3, "Overview must expose exactly 3 layout cards.");
    Expect(cards[0].engineId == EngineId::ProvatFeri && cards[0].active,
           "PROBHAT FERI card must report active state.");
    Expect(cards[1].engineId == EngineId::Bijoy52 && !cards[1].active,
           "BIJOY 52 card must report inactive state.");
    Expect(cards[0].shortcutText == "Ctrl + Alt + P",
           "PROBHAT FERI shortcut display must be Ctrl + Alt + P.");
    Expect(cards[1].shortcutText == "Ctrl + Alt + B",
           "BIJOY 52 shortcut display must be Ctrl + Alt + B.");
    Expect(cards[2].shortcutText == "Ctrl + Alt + E",
           "ENGLISH shortcut display must be Ctrl + Alt + E.");

    // Disable BIJOY 52 and verify switching to it is refused.
    Expect(vm.SetEngineEnabled(EngineId::Bijoy52, false).IsOk(),
           "Disabling BIJOY 52 must succeed.");
    Expect(vm.SwitchLayout(EngineId::Bijoy52).code == StatusCode::InvalidArgument,
           "Switching to a disabled layout must fail.");
    Expect(vm.GetStatusBanner().severity == StatusSeverity::Warning,
           "Disabled layout switch must surface warning banner.");

    // Bijoy ClassicAnsi toggle surfaces honest ANSI table note.
    Expect(vm.SetBijoyOutputMode(BijoyOutputMode::ClassicAnsi).IsOk(),
           "Setting BIJOY 52 ClassicAnsi mode must succeed.");
    Expect(vm.GetStatusBanner().severity == StatusSeverity::Warning,
           "Selecting ClassicAnsi must display honest SutonnyMJ byte-table notice.");
}

void TestFontPreviewsAndIsolation() {
    AppViewModel vm;
    vm.GetFonts().GetScanner().SetScannedFontsForTesting({
        {"Noto Sans Bengali", "Noto Sans Bengali", "Beng", "", FontLicenseStatus::VerifiedRedistributable, true, false},
        {"Hind Siliguri", "Hind Siliguri", "Beng", "", FontLicenseStatus::VerifiedRedistributable, true, false},
        {"Nikosh", "Nikosh", "Beng", "", FontLicenseStatus::Unknown, true, false},
        {"SutonnyMJ", "SutonnyMJ", "Latn", "", FontLicenseStatus::Restricted, true, false},
        {"Inter", "Inter", "Latn", "", FontLicenseStatus::VerifiedRedistributable, true, false},
        {"Roboto", "Roboto", "Latn", "", FontLicenseStatus::VerifiedRedistributable, true, false},
    });

    const auto bijoyPreview = vm.GetFontPreview(EngineId::Bijoy52);
    Expect(bijoyPreview.selectedFont == "SutonnyMJ", "BIJOY 52 default font must be SutonnyMJ.");
    Expect(bijoyPreview.licenseStatus == FontLicenseStatus::Restricted,
           "SutonnyMJ preview must report Restricted license status.");
    Expect(!bijoyPreview.licenseNotice.empty(),
           "SutonnyMJ preview must include proprietary warning notice.");

    Expect(vm.SetEngineFont(EngineId::ProvatFeri, "Nikosh").IsOk(),
           "Setting PROBHAT FERI font to Nikosh must succeed.");
    Expect(vm.GetFontPreview(EngineId::ProvatFeri).licenseStatus == FontLicenseStatus::Unknown,
           "Nikosh preview must honestly report Unknown license status.");
    Expect(vm.GetFontPreview(EngineId::Bijoy52).selectedFont == "SutonnyMJ",
           "Changing PROBHAT FERI font must NOT change BIJOY 52.");
    Expect(vm.GetFontPreview(EngineId::English).selectedFont == "Inter",
           "Changing PROBHAT FERI font must NOT change ENGLISH.");

    Expect(vm.RestoreEngineDefaultFont(EngineId::ProvatFeri).IsOk(),
           "Restoring PROBHAT FERI default font must succeed.");
    Expect(vm.GetFontPreview(EngineId::ProvatFeri).selectedFont == "Noto Sans Bengali",
           "PROBHAT FERI font must restore to Noto Sans Bengali.");
}

void TestShortcutsPersistenceAndAppInfo() {
    AppViewModel vm;
    // Duplicate shortcut must fail cleanly without altering existing chord.
    Expect(vm.UpdateHotkey(
               EngineId::ProvatFeri, ModifierFlags::Ctrl | ModifierFlags::Alt, 'B').code ==
               StatusCode::Conflict,
           "Duplicate shortcut must be rejected with Conflict.");
    Expect(vm.GetSettings().GetHotkeys().provatFeri.virtualKey == 'P',
           "Rejected shortcut must NOT silently modify existing binding.");

    // Valid custom shortcut succeeds.
    Expect(vm.UpdateHotkey(
               EngineId::English, ModifierFlags::Ctrl | ModifierFlags::Shift, 0x79u).IsOk(),
           "Valid custom shortcut Ctrl+Shift+F10 must succeed.");
    Expect(vm.GetSettings().GetHotkeys().english.displayText == "Ctrl + Shift + F10",
           "Shortcut display text must update.");

    // Save & reload round-trip.
    const std::filesystem::path tempDir =
        std::filesystem::temp_directory_path() / "probhat_feri_ui_test";
    std::error_code ec;
    std::filesystem::remove_all(tempDir, ec);
    const std::string prefsFile = (tempDir / "ui_prefs.json").string();

    Expect(vm.SetUiLanguage("en-US").IsOk(), "Setting en-US before save must succeed.");
    Expect(vm.SetEngineFont(EngineId::English, "Roboto").IsOk(),
           "Setting ENGLISH font to Roboto before save must succeed.");
    Expect(vm.SavePreferences(prefsFile).IsOk(), "Saving preferences from ViewModel must succeed.");

    AppViewModel reloaded;
    Expect(reloaded.LoadPreferences(prefsFile).IsOk(),
           "Loading saved preferences into fresh ViewModel must succeed.");
    Expect(reloaded.GetStrings().appTitle == "PROBHAT FERI",
           "Reloaded ViewModel must preserve en-US language.");
    Expect(reloaded.GetFontPreview(EngineId::English).selectedFont == "Roboto",
           "Reloaded ViewModel must sync Roboto into FontController.");
    Expect(reloaded.GetSettings().GetHotkeys().english.displayText == "Ctrl + Shift + F10",
           "Reloaded ViewModel must preserve custom shortcut.");

    Expect(reloaded.ResetSection(SettingsSection::Hotkeys).IsOk(),
           "Resetting Hotkeys section must succeed.");
    Expect(reloaded.GetSettings().GetHotkeys().english.virtualKey == 'E',
           "Resetting Hotkeys must restore Ctrl+Alt+E.");
    Expect(reloaded.GetFontPreview(EngineId::English).selectedFont == "Roboto",
           "Resetting Hotkeys must not touch Font selection.");

    const auto info = reloaded.GetAppInfo();
    Expect(info.productName == "PROBHAT FERI", "AppInfo productName must match.");
    Expect(!info.fontBinariesBundled,
           "AppInfo must honestly report that font binaries are not bundled yet.");

    std::filesystem::remove_all(tempDir, ec);
}

}  // namespace

int main() {
    TestLocalizationAndTabs();
    TestLayoutSwitchingAndCards();
    TestFontPreviewsAndIsolation();
    TestShortcutsPersistenceAndAppInfo();

    if (gFailures != 0) {
        std::cerr << "UiViewModelTests failed with " << gFailures << " error(s).\n";
        return 1;
    }
    std::cout << "UiViewModelTests passed (0 failures).\n";
    return 0;
}
