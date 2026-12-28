#include "CommonTypes.h"
#include "EncodingInterface.h"
#include "EngineInterface.h"
#include "FontInterface.h"
#include "InputEvent.h"
#include "OutputEvent.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

int g_failures = 0;

void Expect(bool condition, const char* description) {
    if (!condition) {
        std::cerr << "[FAIL] " << description << '\n';
        ++g_failures;
    }
}

// Compile-time and interface-conformance probe only (not a real typing engine).
class ContractProbeEngine final : public probhat_feri::IEngine {
public:
    ContractProbeEngine() {
        metadata_.id = probhat_feri::EngineId::English;
        metadata_.englishName = "English";
        metadata_.displayNameUtf16 = u"English";
        metadata_.languageTag = "en-US";
        metadata_.defaultEncoding = probhat_feri::EncodingType::UnicodeUtf16;
        metadata_.version = "0.0.0-probe";
    }

    probhat_feri::EngineId GetId() const noexcept override { return metadata_.id; }
    const probhat_feri::EngineMetadata& GetMetadata() const noexcept override { return metadata_; }
    probhat_feri::EngineState GetState() const noexcept override { return state_; }

    probhat_feri::Status Initialize() override {
        state_ = probhat_feri::EngineState::Initialized;
        return probhat_feri::Status::Ok();
    }

    probhat_feri::Status Activate() override {
        if (state_ == probhat_feri::EngineState::Uninitialized) {
            return probhat_feri::Status::MakeError(
                probhat_feri::StatusCode::NotInitialized, "Engine not initialized");
        }
        state_ = probhat_feri::EngineState::Active;
        return probhat_feri::Status::Ok();
    }

    probhat_feri::Status Deactivate() override {
        state_ = probhat_feri::EngineState::Inactive;
        return probhat_feri::Status::Ok();
    }

    probhat_feri::OutputEvent ProcessKey(const probhat_feri::InputEvent&) override {
        return probhat_feri::OutputEvent::PassThrough();
    }

    probhat_feri::OutputEvent FlushComposition(probhat_feri::CompositionFlushMode mode) override {
        pending_.clear();
        if (mode == probhat_feri::CompositionFlushMode::Cancel) {
            return probhat_feri::OutputEvent::CancelCompositionEvent();
        }
        return probhat_feri::OutputEvent::PassThrough();
    }

    bool HasPendingComposition() const noexcept override { return !pending_.empty(); }
    std::u16string GetPendingComposition() const override { return pending_; }
    void ResetState() override { pending_.clear(); }

private:
    probhat_feri::EngineMetadata metadata_{};
    probhat_feri::EngineState state_ = probhat_feri::EngineState::Uninitialized;
    std::u16string pending_;
};

class ContractProbeFontManager final : public probhat_feri::IFontManager {
public:
    probhat_feri::Status ScanInstalledFonts() override { return probhat_feri::Status::Ok(); }
    probhat_feri::Status RefreshFontList() override { return probhat_feri::Status::Ok(); }
    std::vector<probhat_feri::FontDescriptor> GetAvailableFonts() const override { return {}; }
    probhat_feri::EngineFontPreference GetPreference(probhat_feri::EngineId id) const override {
        probhat_feri::EngineFontPreference pref;
        pref.engineId = id;
        return pref;
    }
    probhat_feri::Status SetSelectedFont(probhat_feri::EngineId, const std::string&) override {
        return probhat_feri::Status::Ok();
    }
    probhat_feri::Status RestoreDefaultFont(probhat_feri::EngineId) override {
        return probhat_feri::Status::Ok();
    }
    std::string ResolvePreviewFont(probhat_feri::EngineId) const override { return {}; }
};

class ContractProbeConverter final : public probhat_feri::IEncodingConverter {
public:
    probhat_feri::EncodingType GetSourceEncoding() const noexcept override {
        return probhat_feri::EncodingType::BijoyLegacyAnsi;
    }
    probhat_feri::EncodingType GetTargetEncoding() const noexcept override {
        return probhat_feri::EncodingType::UnicodeUtf16;
    }
    probhat_feri::EncodingConversionResult ConvertToUnicode(
        const std::vector<std::uint8_t>&) const override {
        return probhat_feri::EncodingConversionResult{};
    }
    probhat_feri::EncodingConversionResult ConvertFromUnicode(
        std::u16string_view) const override {
        return probhat_feri::EncodingConversionResult{};
    }
};

void TestCommonTypes() {
    using namespace probhat_feri;

    Expect(EngineIdToKey(EngineId::ProvatFeri) == "provat_feri", "ProvatFeri key matches");
    Expect(EngineIdToKey(EngineId::Bijoy52) == "bijoy_52", "Bijoy52 key matches");
    Expect(EngineIdToKey(EngineId::English) == "english", "English key matches");

    Expect(EngineIdToEnglishName(EngineId::ProvatFeri) == "PROBHAT FERI", "ProvatFeri English name");
    Expect(EngineIdToEnglishName(EngineId::Bijoy52) == "BIJOY 52", "Bijoy52 English name");
    Expect(EngineIdToEnglishName(EngineId::English) == "English", "English name");

    Expect(EngineIdToDisplayNameUtf16(EngineId::ProvatFeri) == u"প্রভাতফেরী", "ProvatFeri Bengali display name");
    Expect(EngineIdToDisplayNameUtf16(EngineId::Bijoy52) == u"বিজয় ৫২", "Bijoy52 Bengali display name");
    Expect(EngineIdToDisplayNameUtf16(EngineId::English) == u"English", "English display name");

    ModifierFlags mods = ModifierFlags::Ctrl | ModifierFlags::Alt;
    Expect(HasModifier(mods, ModifierFlags::Ctrl), "Ctrl flag detected");
    Expect(HasModifier(mods, ModifierFlags::Alt), "Alt flag detected");
    Expect(!HasModifier(mods, ModifierFlags::Shift), "Shift flag not set");

    mods |= ModifierFlags::AltGr;
    Expect(HasModifier(mods, ModifierFlags::AltGr), "AltGr flag set with |=");

    const Status ok = Status::Ok();
    Expect(ok.IsOk(), "Status::Ok reports IsOk");

    const Status err = Status::MakeError(StatusCode::Conflict, "Hotkey occupied");
    Expect(!err.IsOk() && err.code == StatusCode::Conflict, "Error status preserves code");

    const HotkeyBinding binding{
        EngineId::ProvatFeri,
        ModifierFlags::Ctrl | ModifierFlags::Alt,
        0x50u,  // 'P'
        "Ctrl + Alt + P"
    };
    Expect(binding.IsValid(), "Default ProvatFeri hotkey binding is valid");
}

void TestInputAndOutputEvents() {
    using namespace probhat_feri;

    InputEvent input;
    input.virtualKey = 0x41u;
    input.eventType = KeyEventType::KeyDown;
    input.modifiers = ModifierFlags::Shift | ModifierFlags::Ctrl;

    Expect(input.IsKeyDown(), "InputEvent detects KeyDown");
    Expect(!input.IsKeyUp(), "InputEvent rejects KeyUp on KeyDown");
    Expect(input.IsShiftPressed(), "InputEvent detects Shift");
    Expect(input.IsCtrlPressed(), "InputEvent detects Ctrl");
    Expect(!input.IsAltPressed(), "InputEvent detects unset Alt");

    const OutputEvent pass = OutputEvent::PassThrough();
    Expect(!pass.consumed && pass.action == OutputAction::PassThrough, "PassThrough output event");

    const OutputEvent consumed = OutputEvent::Consume();
    Expect(consumed.consumed && consumed.action == OutputAction::ConsumeOnly, "ConsumeOnly output event");

    const OutputEvent committed = OutputEvent::Commit(u"বাংলা");
    Expect(committed.consumed && committed.action == OutputAction::CommitText, "Commit action set");
    Expect(committed.commitText == u"বাংলা", "UTF-16 Bengali commit text preserved");

    const OutputEvent comp = OutputEvent::Composition(u"ক", 1u);
    Expect(comp.consumed && comp.action == OutputAction::UpdateComposition, "Composition action set");
    Expect(comp.compositionText == u"ক" && comp.caretPosition == 1u, "Composition text and caret match");
}

void TestInterfaceContracts() {
    using namespace probhat_feri;

    ContractProbeEngine probeEngine;
    IEngine& engine = probeEngine;
    Expect(engine.GetState() == EngineState::Uninitialized, "Initial engine state is Uninitialized");
    Expect(!engine.Activate().IsOk(), "Activate before Initialize returns error");
    Expect(engine.Initialize().IsOk(), "Initialize succeeds");
    Expect(engine.Activate().IsOk(), "Activate after Initialize succeeds");
    Expect(engine.GetState() == EngineState::Active, "Engine state is Active");
    Expect(engine.FlushComposition(CompositionFlushMode::Cancel).action == OutputAction::CancelComposition,
           "Cancel flush returns CancelComposition");
    Expect(engine.Deactivate().IsOk(), "Deactivate succeeds");
    Expect(engine.GetState() == EngineState::Inactive, "Engine state is Inactive");

    ContractProbeFontManager probeFonts;
    IFontManager& fonts = probeFonts;
    Expect(fonts.ScanInstalledFonts().IsOk(), "IFontManager ScanInstalledFonts contract callable");
    Expect(fonts.GetPreference(EngineId::Bijoy52).engineId == EngineId::Bijoy52,
           "IFontManager preserves requested EngineId");

    ContractProbeConverter probeConverter;
    IEncodingConverter& converter = probeConverter;
    Expect(converter.GetSourceEncoding() == EncodingType::BijoyLegacyAnsi,
           "IEncodingConverter reports BijoyLegacyAnsi source");
    Expect(converter.GetTargetEncoding() == EncodingType::UnicodeUtf16,
           "IEncodingConverter reports UnicodeUtf16 target");
}

}  // namespace

int main() {
    TestCommonTypes();
    TestInputAndOutputEvents();
    TestInterfaceContracts();

    if (g_failures != 0) {
        std::cerr << "FoundationInterfaceTests failed with " << g_failures << " failure(s).\n";
        return 1;
    }

    std::cout << "FoundationInterfaceTests passed (0 failures).\n";
    return 0;
}
