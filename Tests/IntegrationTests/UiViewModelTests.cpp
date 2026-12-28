#include "AppLifecycle.h"
#include "AppViewModel.h"

#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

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
using probhat_feri::Status;
using probhat_feri::StatusCode;
using probhat_feri::bijoy::BijoyOutputMode;
using probhat_feri::settings::IAutoStartBackend;
using probhat_feri::settings::InterfaceMode;
using probhat_feri::settings::SettingsSection;
using probhat_feri::settings::StartupManager;
using probhat_feri::ui::AppLifecycle;
using probhat_feri::ui::AppViewModel;
using probhat_feri::ui::LifecycleState;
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
    Expect(info.fontBinariesBundled,
           "AppInfo must report bundled license-verified open-source fonts.");

    std::filesystem::remove_all(tempDir, ec);
}

void TestLifecycleAndStartupModes() {
    const std::filesystem::path tempDir =
        std::filesystem::temp_directory_path() / "probhat_feri_lifecycle_test";
    std::error_code ec;
    std::filesystem::remove_all(tempDir, ec);
    const std::string prefsFile = (tempDir / "lifecycle_prefs.json").string();

    std::vector<std::string> sequence;
    AppViewModel vm;
    AppLifecycle::Hooks hooks;
    hooks.initController = [&]() {
        sequence.push_back("controller");
        return Status::Ok();
    };
    hooks.initEngineManager = [&]() {
        sequence.push_back("engine_manager");
        return Status::Ok();
    };
    hooks.activateTsfIntegration = [&]() {
        sequence.push_back("tsf");
        return Status::Ok();
    };
    hooks.prepareSelectedEngine = [&](EngineId) {
        sequence.push_back("engine");
        return Status::Ok();
    };
    hooks.applyInterfaceMode = [&](InterfaceMode mode) {
        sequence.push_back(mode == InterfaceMode::FloatingBar ? "mode_floating" : "mode_taskbar");
    };
    hooks.shutdownController = [&]() {
        sequence.push_back("shutdown");
    };

    AppLifecycle lifecycle(vm, hooks);
    Expect(lifecycle.GetState() == LifecycleState::Stopped,
           "Initial lifecycle state must be Stopped.");
    Expect(!lifecycle.CanProcessInput(),
           "Input processing must be blocked before Ready state.");

    Expect(lifecycle.Start(prefsFile).IsOk(), "First-run lifecycle Start() must succeed.");
    Expect(lifecycle.GetState() == LifecycleState::Ready, "Lifecycle state must be Ready.");
    Expect(lifecycle.CanProcessInput(), "Input processing must be allowed in Ready state.");
    Expect(!lifecycle.IsSettingsWindowOpen(),
           "Large Settings/Main window must NOT auto-open on startup.");
    Expect(lifecycle.GetActiveInterfaceMode() == InterfaceMode::FloatingBar,
           "First-run default InterfaceMode must be FloatingBar.");
    Expect(lifecycle.IsFloatingBarActive() && !lifecycle.IsTaskbarActive(),
           "Floating Bar and Taskbar mode must be strictly mutually exclusive.");

    // Verify exact startup order.
    Expect(sequence.size() == 5 &&
               sequence[0] == "controller" &&
               sequence[1] == "engine_manager" &&
               sequence[2] == "tsf" &&
               sequence[3] == "engine" &&
               sequence[4] == "mode_floating",
           "Startup sequence must strictly follow Controller -> EngineManager -> TSF -> Engine -> Mode.");

    // Duplicate Start() must be idempotent.
    Expect(lifecycle.Start(prefsFile).IsOk(), "Duplicate Start() must succeed safely.");
    Expect(sequence.size() == 5, "Duplicate Start() must not re-run initialization.");

    // Opening & closing Settings window must keep background controller and active mode alive.
    lifecycle.SetSettingsWindowOpen(true);
    Expect(lifecycle.IsSettingsWindowOpen(), "Settings window open flag must track true.");
    lifecycle.SetSettingsWindowOpen(false);
    Expect(!lifecycle.IsSettingsWindowOpen() && lifecycle.CanProcessInput() &&
               lifecycle.IsFloatingBarActive(),
           "Closing Settings must keep Floating Bar and background service running.");

    // Save dragged Floating Bar position and switch to Taskbar mode.
    Expect(vm.SetFloatingBarPosition(912, 640).IsOk(), "Saving Floating Bar position must succeed.");
    Expect(lifecycle.SetInterfaceMode(InterfaceMode::Taskbar, true, prefsFile).IsOk(),
           "Switching to Taskbar mode must succeed.");
    Expect(!lifecycle.IsFloatingBarActive() && lifecycle.IsTaskbarActive(),
           "Switching to Taskbar must hide Floating Bar (mutual exclusion).");

    lifecycle.Shutdown(true, prefsFile);
    Expect(lifecycle.GetState() == LifecycleState::Stopped, "Shutdown must enter Stopped state.");
    Expect(!lifecycle.CanProcessInput() && !lifecycle.IsFloatingBarActive() &&
               !lifecycle.IsTaskbarActive(),
           "Shutdown must stop input processing and clear both UI modes.");

    // Simulate Windows restart: fresh ViewModel + AppLifecycle must restore Taskbar mode & coordinates.
    AppViewModel restartedVm;
    AppLifecycle restartedLifecycle(restartedVm);
    Expect(restartedLifecycle.Start(prefsFile).IsOk(), "Restarted lifecycle Start() must succeed.");
    Expect(restartedLifecycle.GetActiveInterfaceMode() == InterfaceMode::Taskbar,
           "Restart must restore saved Taskbar mode.");
    Expect(!restartedLifecycle.IsFloatingBarActive() && restartedLifecycle.IsTaskbarActive(),
           "Restarted Taskbar mode must keep Floating Bar hidden.");
    Expect(restartedVm.GetSettings().GetGeneral().floatingBarX == 912 &&
               restartedVm.GetSettings().GetGeneral().floatingBarY == 640,
           "Restart must restore saved Floating Bar coordinates.");

    std::filesystem::remove_all(tempDir, ec);
}

class FakeAutoStartBackend final : public IAutoStartBackend {
public:
    bool failNext = false;
    bool enabled = false;
    std::string lastCommand;

    Status SetEnabled(bool wantEnabled, const std::string& commandLine) override {
        if (failNext) {
            failNext = false;
            return Status::MakeError(StatusCode::InternalError, "Simulated registry failure.");
        }
        enabled = wantEnabled;
        lastCommand = commandLine;
        return Status::Ok();
    }

    Status IsEnabled(bool& outEnabled) const override {
        outEnabled = enabled;
        return Status::Ok();
    }
};

void TestAutoStartBackendAndRollback() {
    FakeAutoStartBackend backend;
    StartupManager manager(backend);
    AppViewModel vm;

    Expect(!vm.GetSettings().GetGeneral().launchOnStartup,
           "Default auto-start setting must be disabled until user enables it.");

    Expect(vm.SetLaunchOnStartup(true, &manager, "C:\\Program Files\\ProbhatFeri\\bin\\ProbhatFeri.exe").IsOk(),
           "Enabling auto-start via backend must succeed.");
    Expect(backend.enabled &&
               backend.lastCommand == "\"C:\\Program Files\\ProbhatFeri\\bin\\ProbhatFeri.exe\" --autostart",
           "Auto-start command line must quote exe path and include --autostart.");
    Expect(vm.GetSettings().GetGeneral().launchOnStartup,
           "GeneralSettings.launchOnStartup must reflect enabled state.");

    // Simulated OS registry failure must leave previous preference untouched.
    backend.failNext = true;
    Expect(!vm.SetLaunchOnStartup(false, &manager).IsOk(),
           "Failed OS auto-start change must return error.");
    Expect(vm.GetSettings().GetGeneral().launchOnStartup,
           "Failed OS auto-start toggle must preserve previous preference.");
    Expect(vm.GetStatusBanner().severity == StatusSeverity::Error,
           "Failed OS auto-start toggle must surface error status banner.");

    Expect(vm.SetLaunchOnStartup(false, &manager).IsOk(),
           "Disabling auto-start must succeed.");
    Expect(!backend.enabled && !vm.GetSettings().GetGeneral().launchOnStartup,
           "Disabling auto-start must clear backend and preference.");
}

}  // namespace

int main() {
    TestLocalizationAndTabs();
    TestLayoutSwitchingAndCards();
    TestFontPreviewsAndIsolation();
    TestShortcutsPersistenceAndAppInfo();
    TestLifecycleAndStartupModes();
    TestAutoStartBackendAndRollback();

    if (gFailures != 0) {
        std::cerr << "UiViewModelTests failed with " << gFailures << " error(s).\n";
        return 1;
    }
    std::cout << "UiViewModelTests passed (0 failures).\n";
    return 0;
}
