#include "SettingsController.h"

#include <filesystem>
#include <fstream>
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
using probhat_feri::HotkeyBinding;
using probhat_feri::HotkeyManager;
using probhat_feri::IHotkeyBackend;
using probhat_feri::ModifierFlags;
using probhat_feri::Status;
using probhat_feri::StatusCode;
using probhat_feri::bijoy::BijoyOutputMode;
using probhat_feri::fonts::FontController;
using probhat_feri::settings::FontSettings;
using probhat_feri::settings::GeneralSettings;
using probhat_feri::settings::HotkeySettings;
using probhat_feri::settings::LayoutSettings;
using probhat_feri::settings::SettingsController;
using probhat_feri::settings::SettingsSection;
using probhat_feri::settings::UserPreferences;

class ConflictBackend final : public IHotkeyBackend {
public:
    std::uint32_t blockedVirtualKey = 0;

    Status RegisterSystemHotkey(const HotkeyBinding& binding) override {
        if (binding.virtualKey == blockedVirtualKey) {
            return Status::MakeError(StatusCode::Conflict, "Simulated OS hotkey conflict.");
        }
        return Status::Ok();
    }

    void UnregisterSystemHotkey(EngineId) override {}
};

void TestDefaultsAndValidation() {
    const UserPreferences defaults = UserPreferences::CreateDefault();
    Expect(defaults.Validate().IsOk(), "Default UserPreferences must be valid.");
    Expect(defaults.schemaVersion == UserPreferences::kCurrentSchemaVersion,
           "Default schema version must match kCurrentSchemaVersion.");
    Expect(defaults.general.uiLanguage == "bn-BD",
           "Default UI language must be bn-BD.");
    Expect(defaults.layout.defaultActiveEngine == EngineId::English,
           "Default active engine must be English.");
    Expect(defaults.layout.bijoyOutputMode == BijoyOutputMode::Unicode,
           "Default BIJOY 52 output mode must be Unicode.");
    Expect(defaults.fonts.provatFeriFont == "Noto Sans Bengali",
           "Default PROBHAT FERI font must be Noto Sans Bengali.");
    Expect(defaults.fonts.bijoy52Font == "SutonnyMJ",
           "Default BIJOY 52 font must be SutonnyMJ.");
    Expect(defaults.fonts.englishFont == "Inter",
           "Default ENGLISH font must be Inter.");
    Expect(defaults.hotkeys.provatFeri.virtualKey == HotkeyManager::kVirtualKeyP,
           "Default PROBHAT FERI shortcut key must be P.");
    Expect(defaults.hotkeys.bijoy52.virtualKey == HotkeyManager::kVirtualKeyB,
           "Default BIJOY 52 shortcut key must be B.");
    Expect(defaults.hotkeys.english.virtualKey == HotkeyManager::kVirtualKeyE,
           "Default ENGLISH shortcut key must be E.");

    // General validation
    GeneralSettings badGen = defaults.general;
    badGen.uiLanguage = "fr-FR";
    Expect(badGen.Validate().code == StatusCode::InvalidArgument,
           "Unsupported UI language must fail validation.");

    // Layout validation
    LayoutSettings allDisabled = defaults.layout;
    allDisabled.provatFeriEnabled = false;
    allDisabled.bijoy52Enabled = false;
    allDisabled.englishEnabled = false;
    Expect(allDisabled.Validate().code == StatusCode::InvalidArgument,
           "Disabling all three engines must fail validation.");

    LayoutSettings disabledDefault = defaults.layout;
    disabledDefault.englishEnabled = false;
    Expect(disabledDefault.Validate().code == StatusCode::InvalidArgument,
           "Disabling the default active engine must fail validation.");

    // Font validation
    FontSettings emptyFont = defaults.fonts;
    emptyFont.bijoy52Font.clear();
    Expect(emptyFont.Validate().code == StatusCode::InvalidArgument,
           "Empty font family name must fail validation.");

    // Hotkey validation: bare key rejected, duplicate chord rejected.
    HotkeySettings hk = defaults.hotkeys;
    HotkeyBinding bareKey{EngineId::ProvatFeri, ModifierFlags::None, 'P', "P"};
    Expect(hk.SetBinding(bareKey).code == StatusCode::InvalidArgument,
           "Hotkey without modifier keys must be rejected.");

    HotkeyBinding dupKey{
        EngineId::ProvatFeri, ModifierFlags::Ctrl | ModifierFlags::Alt, 'B', "Ctrl + Alt + B"};
    Expect(hk.SetBinding(dupKey).code == StatusCode::Conflict,
           "Duplicate hotkey chord across engines must be rejected.");
}

void TestJsonRoundTripAndCorruptionSafety() {
    UserPreferences custom = UserPreferences::CreateDefault();
    custom.general.uiLanguage = "en-US";
    custom.general.launchOnStartup = true;
    custom.general.showStatusIndicator = false;
    custom.general.soundFeedback = true;
    custom.layout.defaultActiveEngine = EngineId::ProvatFeri;
    custom.layout.bijoyOutputMode = BijoyOutputMode::ClassicAnsi;
    custom.layout.englishPassThroughMode = false;
    custom.fonts.provatFeriFont = "Hind Siliguri";
    custom.fonts.bijoy52Font = "SutonnyOMJ";
    custom.fonts.englishFont = "Roboto";

    HotkeyBinding customProvat{
        EngineId::ProvatFeri,
        ModifierFlags::Ctrl | ModifierFlags::Shift,
        0x78u,  // F9
        "Ctrl + Shift + F9"};
    Expect(custom.hotkeys.SetBinding(customProvat).IsOk(),
           "Setting custom Ctrl+Shift+F9 hotkey must succeed.");

    const std::string json = custom.SerializeToJson();
    UserPreferences loaded;
    Expect(UserPreferences::DeserializeFromJson(json, loaded).IsOk(),
           "Deserializing valid serialized JSON must succeed.");
    Expect(loaded == custom,
           "Deserialized UserPreferences must match original exactly.");

    // Escaped strings must survive round-trip.
    UserPreferences escaped = custom;
    escaped.fonts.englishFont = "My \"Custom\"\\Font";
    const std::string escJson = escaped.SerializeToJson();
    UserPreferences escLoaded;
    Expect(UserPreferences::DeserializeFromJson(escJson, escLoaded).IsOk(),
           "JSON with escaped quotes/backslashes must parse cleanly.");
    Expect(escLoaded.fonts.englishFont == "My \"Custom\"\\Font",
           "Escaped characters must round-trip faithfully.");

    // Corrupt JSON must leave target unchanged.
    UserPreferences sentinel = custom;
    Expect(UserPreferences::DeserializeFromJson("{not valid json", sentinel).code ==
               StatusCode::EncodingError,
           "Corrupt JSON must fail with EncodingError.");
    Expect(sentinel == custom,
           "Corrupt JSON load must leave existing preferences untouched.");

    // Unsupported schema version must fail.
    const std::string badVer = R"({"schemaVersion": 99})";
    Expect(UserPreferences::DeserializeFromJson(badVer, sentinel).code ==
               StatusCode::Unsupported,
           "Unsupported schemaVersion must return Unsupported.");
    Expect(sentinel == custom,
           "Unsupported schemaVersion must leave existing preferences untouched.");

    // Duplicate hotkeys inside JSON must be rejected.
    const std::string dupJson = R"({
      "schemaVersion": 1,
      "hotkeys": {
        "provat_feri": { "modifiers": ["Ctrl", "Alt"], "key": "B" },
        "bijoy_52": { "modifiers": ["Ctrl", "Alt"], "key": "B" },
        "english": { "modifiers": ["Ctrl", "Alt"], "key": "E" }
      }
    })";
    Expect(UserPreferences::DeserializeFromJson(dupJson, sentinel).code == StatusCode::Conflict,
           "Duplicate hotkeys in JSON must fail with Conflict.");
}

void TestAtomicFilePersistenceAndController() {
    const std::filesystem::path tempDir =
        std::filesystem::temp_directory_path() / "probhat_feri_settings_test";
    std::error_code ec;
    std::filesystem::remove_all(tempDir, ec);
    const std::filesystem::path prefsPath = tempDir / "user_preferences.json";
    const std::filesystem::path tmpPath = tempDir / "user_preferences.json.tmp";

    SettingsController controller;
    Expect(!controller.IsDirty(), "Fresh SettingsController must start clean.");

    Expect(controller.SetEngineFont(EngineId::ProvatFeri, "Hind Siliguri").IsOk(),
           "SetEngineFont for PROBHAT FERI must succeed.");
    Expect(controller.IsDirty(), "Modifying font must mark SettingsController dirty.");
    Expect(controller.GetFonts().bijoy52Font == "SutonnyMJ",
           "Changing PROBHAT FERI font setting must not affect BIJOY 52.");
    Expect(controller.GetFonts().englishFont == "Inter",
           "Changing PROBHAT FERI font setting must not affect ENGLISH.");

    HotkeyBinding altEnglish{
        EngineId::English, ModifierFlags::Ctrl | ModifierFlags::Alt, '0', "Ctrl + Alt + 0"};
    Expect(controller.SetHotkeyBinding(altEnglish).IsOk(),
           "Updating ENGLISH hotkey must succeed.");

    Expect(controller.SaveToFile(prefsPath.string()).IsOk(),
           "Atomic SaveToFile must succeed.");
    Expect(!controller.IsDirty(), "SaveToFile must clear dirty flag.");
    Expect(std::filesystem::exists(prefsPath, ec),
           "Saved preferences file must exist on disk.");
    Expect(!std::filesystem::exists(tmpPath, ec),
           "Temporary .tmp file must not remain after atomic rename.");

    SettingsController reloaded;
    Expect(reloaded.LoadFromFile(prefsPath.string()).IsOk(),
           "LoadFromFile must succeed for saved preferences.");
    Expect(!reloaded.IsDirty(), "LoadFromFile must clear dirty flag.");
    Expect(reloaded.GetPreferences() == controller.GetPreferences(),
           "Reloaded preferences must match saved preferences.");

    // Section reset must only reset the requested section.
    Expect(reloaded.ResetSectionToDefaults(SettingsSection::Fonts).IsOk(),
           "ResetSectionToDefaults(Fonts) must succeed.");
    Expect(reloaded.GetFonts().provatFeriFont == "Noto Sans Bengali",
           "Fonts reset must restore PROBHAT FERI default font.");
    Expect(reloaded.GetHotkeys().english.virtualKey == '0',
           "Fonts reset must NOT reset Hotkeys section.");

    Expect(reloaded.ResetAllToDefaults().IsOk(),
           "ResetAllToDefaults must succeed.");
    Expect(reloaded.GetPreferences() == UserPreferences::CreateDefault(),
           "ResetAllToDefaults must restore default preferences.");

    // Corrupt file on disk must fail cleanly without overwriting in-memory state.
    {
        std::ofstream bad(prefsPath, std::ios::out | std::ios::trunc);
        bad << "{broken";
    }
    Expect(reloaded.SetEngineFont(EngineId::English, "Roboto").IsOk(),
           "Setting Roboto must succeed before corrupt load test.");
    Expect(reloaded.LoadFromFile(prefsPath.string()).code == StatusCode::EncodingError,
           "Loading corrupt file must return EncodingError.");
    Expect(reloaded.GetFonts().englishFont == "Roboto",
           "Failed corrupt load must preserve current in-memory settings.");

    // Missing file must return NotFound.
    Expect(reloaded.LoadFromFile((tempDir / "does_not_exist.json").string()).code ==
               StatusCode::NotFound,
           "Loading missing file must return NotFound.");

    std::filesystem::remove_all(tempDir, ec);
}

void TestRuntimeSyncAndConflictRollback() {
    SettingsController controller;
    Expect(controller.SetEngineFont(EngineId::ProvatFeri, "Hind Siliguri").IsOk(),
           "Setting PROBHAT FERI font must succeed.");
    Expect(controller.SetEngineFont(EngineId::Bijoy52, "SutonnyOMJ").IsOk(),
           "Setting BIJOY 52 font must succeed.");

    FontController fontManager;
    ConflictBackend backend;
    HotkeyManager hotkeyManager(&backend);
    Expect(hotkeyManager.RegisterDefaultBindings().IsOk(),
           "RegisterDefaultBindings must succeed.");

    // Apply valid settings to runtime.
    Expect(controller.ApplyToRuntime(fontManager, hotkeyManager).IsOk(),
           "ApplyToRuntime must succeed.");
    Expect(fontManager.GetPreference(EngineId::ProvatFeri).selectedFontFamily == "Hind Siliguri",
           "FontController must receive PROBHAT FERI font from settings.");
    Expect(fontManager.GetPreference(EngineId::Bijoy52).selectedFontFamily == "SutonnyOMJ",
           "FontController must receive BIJOY 52 font from settings.");
    Expect(fontManager.GetPreference(EngineId::English).selectedFontFamily == "Inter",
           "FontController must keep ENGLISH default font.");

    // Simulate an OS-occupied shortcut ('X') and verify rollback leaves defaults intact.
    backend.blockedVirtualKey = 'X';
    HotkeyBinding blocked{
        EngineId::ProvatFeri, ModifierFlags::Ctrl | ModifierFlags::Alt, 'X', "Ctrl + Alt + X"};
    Expect(controller.SetHotkeyBinding(blocked).IsOk(),
           "Settings itself accepts non-duplicate chord before OS registration.");
    Expect(controller.ApplyToRuntime(fontManager, hotkeyManager).code == StatusCode::Conflict,
           "ApplyToRuntime must report Conflict when OS blocks shortcut.");
    const auto* afterRollback = hotkeyManager.GetBinding(EngineId::ProvatFeri);
    Expect(afterRollback != nullptr &&
               afterRollback->virtualKey == HotkeyManager::kVirtualKeyP,
           "HotkeyManager must roll back to Ctrl+Alt+P on conflict without silent override.");
    Expect(hotkeyManager.HasBinding(EngineId::Bijoy52) &&
               hotkeyManager.HasBinding(EngineId::English),
           "Rollback must preserve BIJOY 52 and ENGLISH shortcuts.");

    // CaptureFromRuntime must pull live values back into settings.
    Expect(fontManager.SetSelectedFont(EngineId::English, "Roboto").IsOk(),
           "Direct FontController update must succeed.");
    controller.CaptureFromRuntime(fontManager, hotkeyManager);
    Expect(controller.GetFonts().englishFont == "Roboto",
           "CaptureFromRuntime must reflect FontController selection.");
    Expect(controller.GetHotkeys().provatFeri.virtualKey == HotkeyManager::kVirtualKeyP,
           "CaptureFromRuntime must reflect live rolled-back HotkeyManager binding.");
    Expect(controller.IsDirty(),
           "CaptureFromRuntime must mark controller dirty.");
}

}  // namespace

int main() {
    TestDefaultsAndValidation();
    TestJsonRoundTripAndCorruptionSafety();
    TestAtomicFilePersistenceAndController();
    TestRuntimeSyncAndConflictRollback();

    if (gFailures != 0) {
        std::cerr << "SettingsTests failed with " << gFailures << " error(s).\n";
        return 1;
    }
    std::cout << "SettingsTests passed (0 failures).\n";
    return 0;
}
