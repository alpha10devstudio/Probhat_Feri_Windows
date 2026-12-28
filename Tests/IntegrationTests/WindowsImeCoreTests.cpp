#include "CompositionManager.h"
#include "TSFIntegration.h"
#include "TextStore.h"

#include <iostream>
#include <memory>
#include <string>

namespace {

int g_failures = 0;

void Expect(bool condition, const char* description) {
    if (!condition) {
        std::cerr << "[FAIL] " << description << '\n';
        ++g_failures;
    }
}

class ProbeEngine final : public probhat_feri::IEngine {
public:
    explicit ProbeEngine(probhat_feri::EngineId id) {
        metadata_.id = id;
        metadata_.englishName = std::string(probhat_feri::EngineIdToEnglishName(id));
        metadata_.displayNameUtf16 = std::u16string(probhat_feri::EngineIdToDisplayNameUtf16(id));
        metadata_.languageTag = "en-US";
        metadata_.defaultEncoding = probhat_feri::EncodingType::UnicodeUtf16;
        metadata_.version = "probe";
    }

    probhat_feri::EngineId GetId() const noexcept override { return metadata_.id; }
    const probhat_feri::EngineMetadata& GetMetadata() const noexcept override { return metadata_; }
    probhat_feri::EngineState GetState() const noexcept override { return state_; }
    probhat_feri::Status Initialize() override {
        state_ = probhat_feri::EngineState::Initialized;
        return probhat_feri::Status::Ok();
    }
    probhat_feri::Status Activate() override {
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
    probhat_feri::OutputEvent FlushComposition(probhat_feri::CompositionFlushMode) override {
        return probhat_feri::OutputEvent::PassThrough();
    }
    bool HasPendingComposition() const noexcept override { return false; }
    std::u16string GetPendingComposition() const override { return {}; }
    void ResetState() override {}

private:
    probhat_feri::EngineMetadata metadata_{};
    probhat_feri::EngineState state_ = probhat_feri::EngineState::Uninitialized;
};

void TestCaretAndCompositionState() {
    using namespace probhat_feri::ime;

    Expect(ClampCaretOffset(0, 5) == 0, "Caret 0 within length 5 stays 0");
    Expect(ClampCaretOffset(3, 5) == 3, "Caret 3 within length 5 stays 3");
    Expect(ClampCaretOffset(99, 5) == 5, "Caret beyond length clamps to length");

    CompositionState state;
    Expect(!state.IsActive() && state.GetText().empty(), "CompositionState starts inactive");

    state.Set(u"বাংলা", 99);
    Expect(state.IsActive(), "CompositionState becomes active on Set");
    Expect(state.GetText() == u"বাংলা", "CompositionState preserves UTF-16 Bengali text");
    Expect(state.GetCaret() == state.GetText().size(), "CompositionState clamps caret to text size");

    const std::u16string committed = state.Commit();
    Expect(committed == u"বাংলা", "Commit returns accumulated text");
    Expect(!state.IsActive() && state.GetText().empty() && state.GetCaret() == 0,
           "Commit resets active state, text, and caret");

    state.Set(u"কখ", 1);
    state.Cancel();
    Expect(!state.IsActive() && state.GetText().empty() && state.GetCaret() == 0,
           "Cancel clears composition state cleanly");
}

void TestKeySnapshotTranslation() {
    using namespace probhat_feri;
    using namespace probhat_feri::ime;

    KeySnapshot plain;
    plain.virtualKey = 0x41u;
    plain.scanCode = 0x1Eu;
    plain.isKeyDown = true;
    plain.shiftDown = true;
    plain.capsLockOn = true;

    const InputEvent e1 = BuildInputEvent(plain);
    Expect(e1.IsKeyDown() && e1.virtualKey == 0x41u && e1.scanCode == 0x1Eu,
           "Plain snapshot preserves VK, scan code, and KeyDown");
    Expect(e1.IsShiftPressed() && e1.IsCapsLockOn() && !e1.IsAltGrPressed(),
           "Shift and CapsLock mapped without AltGr");

    // International AltGr chord: LCtrl + RAlt (no RCtrl, no LAlt)
    KeySnapshot altGr;
    altGr.virtualKey = HotkeyManager::kVirtualKeyP;
    altGr.leftCtrlDown = true;
    altGr.rightAltDown = true;

    const InputEvent e2 = BuildInputEvent(altGr);
    Expect(e2.IsAltGrPressed() && e2.IsCtrlPressed() && e2.IsAltPressed(),
           "LCtrl + RAlt detected as AltGr");

    // Standard Ctrl + Alt chord (LCtrl + LAlt) must NOT trigger AltGr.
    KeySnapshot leftCtrlAlt;
    leftCtrlAlt.virtualKey = HotkeyManager::kVirtualKeyP;
    leftCtrlAlt.leftCtrlDown = true;
    leftCtrlAlt.leftAltDown = true;

    const InputEvent e3 = BuildInputEvent(leftCtrlAlt);
    Expect(!e3.IsAltGrPressed() && e3.IsCtrlPressed() && e3.IsAltPressed(),
           "LCtrl + LAlt is NOT treated as AltGr");

    // Explicit AltGr flag
    KeySnapshot explicitAltGr;
    explicitAltGr.virtualKey = 0x45u;
    explicitAltGr.rightAltActsAsAltGr = true;
    Expect(BuildInputEvent(explicitAltGr).IsAltGrPressed(),
           "Explicit rightAltActsAsAltGr sets AltGr modifier");
}

void TestTSFIntegrationKeyFiltering() {
    using namespace probhat_feri;
    using namespace probhat_feri::ime;

    TSFIntegration integration;
    Expect(integration.Initialize().IsOk(), "TSFIntegration initializes cleanly");
    Expect(integration.GetActiveEngineId() == EngineId::English,
           "Default active engine on TSFIntegration::Initialize is English");
    Expect(integration.GetController().GetEngineManager().GetEngineCount() == 3u,
           "All three real engines are registered by TSFIntegration::Initialize");

    // Ctrl + Alt + P/B/E hotkeys should be eaten (non-mutating ShouldEatKey).
    KeySnapshot ctrlAltP;
    ctrlAltP.virtualKey = HotkeyManager::kVirtualKeyP;
    ctrlAltP.leftCtrlDown = true;
    ctrlAltP.leftAltDown = true;
    Expect(integration.ShouldEatKey(BuildInputEvent(ctrlAltP)),
           "ShouldEatKey returns true for Ctrl+Alt+P");

    // AltGr + P must NOT be eaten as an engine switch hotkey.
    KeySnapshot altGrP;
    altGrP.virtualKey = HotkeyManager::kVirtualKeyP;
    altGrP.leftCtrlDown = true;
    altGrP.rightAltDown = true;
    Expect(!integration.ShouldEatKey(BuildInputEvent(altGrP)),
           "ShouldEatKey ignores AltGr+P");

    // When English is active in native pass-through mode, normal typing keys pass through.
    KeySnapshot letterA;
    letterA.virtualKey = 0x41u;
    Expect(!integration.ShouldEatKey(BuildInputEvent(letterA)),
           "ShouldEatKey passes through typing key in English pass-through mode");

    // Switch to PROBHAT FERI -> typing key is eaten, Ctrl+C passes through.
    Expect(integration.GetController().SwitchEngine(EngineId::ProvatFeri).IsOk(),
           "Switch to ProvatFeri");
    Expect(integration.ShouldEatKey(BuildInputEvent(letterA)),
           "ShouldEatKey returns true for typing key when ProvatFeri is active");

    KeySnapshot ctrlC;
    ctrlC.virtualKey = 0x43u;
    ctrlC.leftCtrlDown = true;
    Expect(!integration.ShouldEatKey(BuildInputEvent(ctrlC)),
           "ShouldEatKey preserves application shortcut Ctrl+C");

    integration.Shutdown();
    Expect(!integration.ShouldEatKey(BuildInputEvent(ctrlAltP)),
           "ShouldEatKey returns false after Shutdown");
}

}  // namespace

int main() {
    TestCaretAndCompositionState();
    TestKeySnapshotTranslation();
    TestTSFIntegrationKeyFiltering();

    if (g_failures != 0) {
        std::cerr << "WindowsImeCoreTests failed with " << g_failures << " failure(s).\n";
        return 1;
    }

    std::cout << "WindowsImeCoreTests passed (0 failures).\n";
    return 0;
}
