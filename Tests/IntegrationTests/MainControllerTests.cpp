#include "Controller.h"
#include "EngineManager.h"
#include "HotkeyManager.h"
#include "InputRouter.h"
#include "StateManager.h"

#include <iostream>
#include <memory>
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

// Test-only IEngine probe used strictly to verify Main Controller orchestration
// without prematurely implementing the three real engines (Phases 04-06).
class TestEngine final : public probhat_feri::IEngine {
public:
    explicit TestEngine(probhat_feri::EngineId id,
                        std::u16string tag,
                        bool failActivate = false)
        : tag_(std::move(tag)), failActivate_(failActivate) {
        metadata_.id = id;
        metadata_.englishName = std::string(probhat_feri::EngineIdToEnglishName(id));
        metadata_.displayNameUtf16 = std::u16string(probhat_feri::EngineIdToDisplayNameUtf16(id));
        metadata_.languageTag = (id == probhat_feri::EngineId::English) ? "en-US" : "bn-BD";
        metadata_.defaultEncoding = probhat_feri::EncodingType::UnicodeUtf16;
        metadata_.version = "test";
    }

    probhat_feri::EngineId GetId() const noexcept override { return metadata_.id; }
    const probhat_feri::EngineMetadata& GetMetadata() const noexcept override { return metadata_; }
    probhat_feri::EngineState GetState() const noexcept override { return state_; }

    probhat_feri::Status Initialize() override {
        state_ = probhat_feri::EngineState::Initialized;
        ++initCount_;
        return probhat_feri::Status::Ok();
    }

    probhat_feri::Status Activate() override {
        if (failActivate_) {
            state_ = probhat_feri::EngineState::Error;
            return probhat_feri::Status::MakeError(
                probhat_feri::StatusCode::InternalError, "Simulated activation failure");
        }
        state_ = probhat_feri::EngineState::Active;
        ++activateCount_;
        return probhat_feri::Status::Ok();
    }

    probhat_feri::Status Deactivate() override {
        state_ = probhat_feri::EngineState::Inactive;
        ++deactivateCount_;
        return probhat_feri::Status::Ok();
    }

    probhat_feri::OutputEvent ProcessKey(const probhat_feri::InputEvent& input) override {
        ++keysProcessed_;
        if (!input.IsKeyDown()) {
            return probhat_feri::OutputEvent::PassThrough();
        }
        // Accumulate into this engine's private buffer for composition-leak testing.
        pendingComposition_ += tag_;
        return probhat_feri::OutputEvent::Composition(
            pendingComposition_, pendingComposition_.size());
    }

    probhat_feri::OutputEvent FlushComposition(probhat_feri::CompositionFlushMode mode) override {
        ++flushCount_;
        lastFlushMode_ = mode;
        const std::u16string buffer = std::move(pendingComposition_);
        pendingComposition_.clear();
        if (buffer.empty()) {
            return probhat_feri::OutputEvent::PassThrough();
        }
        if (mode == probhat_feri::CompositionFlushMode::Cancel) {
            return probhat_feri::OutputEvent::CancelCompositionEvent();
        }
        return probhat_feri::OutputEvent::Commit(buffer);
    }

    bool HasPendingComposition() const noexcept override {
        return !pendingComposition_.empty();
    }

    std::u16string GetPendingComposition() const override {
        return pendingComposition_;
    }

    void ResetState() override {
        pendingComposition_.clear();
    }

    int GetInitCount() const noexcept { return initCount_; }
    int GetActivateCount() const noexcept { return activateCount_; }
    int GetDeactivateCount() const noexcept { return deactivateCount_; }
    int GetKeysProcessed() const noexcept { return keysProcessed_; }
    int GetFlushCount() const noexcept { return flushCount_; }
    probhat_feri::CompositionFlushMode GetLastFlushMode() const noexcept { return lastFlushMode_; }

private:
    probhat_feri::EngineMetadata metadata_{};
    probhat_feri::EngineState state_ = probhat_feri::EngineState::Uninitialized;
    std::u16string tag_;
    bool failActivate_ = false;
    std::u16string pendingComposition_;
    int initCount_ = 0;
    int activateCount_ = 0;
    int deactivateCount_ = 0;
    int keysProcessed_ = 0;
    int flushCount_ = 0;
    probhat_feri::CompositionFlushMode lastFlushMode_ = probhat_feri::CompositionFlushMode::Commit;
};

class TestHotkeyBackend final : public probhat_feri::IHotkeyBackend {
public:
    explicit TestHotkeyBackend(probhat_feri::EngineId occupiedTarget = probhat_feri::EngineId::None)
        : occupiedTarget_(occupiedTarget) {}

    probhat_feri::Status RegisterSystemHotkey(
        const probhat_feri::HotkeyBinding& binding) override {
        if (binding.targetEngine == occupiedTarget_) {
            return probhat_feri::Status::MakeError(
                probhat_feri::StatusCode::Conflict, "Occupied by OS");
        }
        registered_.push_back(binding.targetEngine);
        return probhat_feri::Status::Ok();
    }

    void UnregisterSystemHotkey(probhat_feri::EngineId targetEngine) override {
        unregistered_.push_back(targetEngine);
    }

    std::vector<probhat_feri::EngineId> registered_;
    std::vector<probhat_feri::EngineId> unregistered_;

private:
    probhat_feri::EngineId occupiedTarget_;
};

probhat_feri::InputEvent MakeKeyDown(std::uint32_t vk,
                                     probhat_feri::ModifierFlags mods =
                                         probhat_feri::ModifierFlags::None,
                                     bool isRepeat = false) {
    probhat_feri::InputEvent e;
    e.virtualKey = vk;
    e.eventType = probhat_feri::KeyEventType::KeyDown;
    e.modifiers = mods;
    e.isRepeat = isRepeat;
    return e;
}

void TestRegistrationAndInitialization() {
    using namespace probhat_feri;

    EngineManager manager;
    Expect(!manager.RegisterEngine(nullptr).IsOk(), "Reject null engine registration");

    Expect(manager.RegisterEngine(std::make_unique<TestEngine>(EngineId::None, u"")).code ==
               StatusCode::InvalidArgument,
           "Reject EngineId::None registration");

    Expect(manager.RegisterEngine(std::make_unique<TestEngine>(EngineId::ProvatFeri, u"ক")).IsOk(),
           "Register ProvatFeri succeeds");
    Expect(manager.RegisterEngine(std::make_unique<TestEngine>(EngineId::ProvatFeri, u"খ")).code ==
               StatusCode::Conflict,
           "Duplicate engine registration rejected");
    Expect(manager.RegisterEngine(std::make_unique<TestEngine>(EngineId::Bijoy52, u"ব")).IsOk(),
           "Register Bijoy52 succeeds");
    Expect(manager.RegisterEngine(std::make_unique<TestEngine>(EngineId::English, u"A")).IsOk(),
           "Register English succeeds");
    Expect(manager.GetEngineCount() == 3u, "Three engines registered");
}

void TestExclusiveSwitchingAndCompositionIsolation() {
    using namespace probhat_feri;

    Controller controller;
    auto provat = std::make_unique<TestEngine>(EngineId::ProvatFeri, u"ক");
    auto bijoy = std::make_unique<TestEngine>(EngineId::Bijoy52, u"ব");
    auto english = std::make_unique<TestEngine>(EngineId::English, u"E");

    TestEngine* provatPtr = provat.get();
    TestEngine* bijoyPtr = bijoy.get();
    TestEngine* englishPtr = english.get();

    Expect(controller.RegisterEngine(std::move(provat)).IsOk(), "Controller registers ProvatFeri");
    Expect(controller.RegisterEngine(std::move(bijoy)).IsOk(), "Controller registers Bijoy52");
    Expect(controller.RegisterEngine(std::move(english)).IsOk(), "Controller registers English");

    int callbackCount = 0;
    EngineId lastPrevious = EngineId::None;
    EngineId lastCurrent = EngineId::None;
    controller.GetStateManager().SetActiveEngineChangedCallback(
        [&](EngineId prev, EngineId curr) {
            ++callbackCount;
            lastPrevious = prev;
            lastCurrent = curr;
        });

    Expect(controller.Initialize(EngineId::ProvatFeri, true).IsOk(),
           "Controller initializes with ProvatFeri active");
    Expect(controller.GetActiveEngineId() == EngineId::ProvatFeri, "ProvatFeri is active");
    Expect(provatPtr->GetState() == EngineState::Active &&
               bijoyPtr->GetState() == EngineState::Initialized &&
               englishPtr->GetState() == EngineState::Initialized,
           "Only one engine is Active after Initialize");
    Expect(callbackCount == 1 && lastPrevious == EngineId::None &&
               lastCurrent == EngineId::ProvatFeri,
           "Active engine changed callback fired on initial activation");

    // Feed key into ProvatFeri -> creates pending composition in ProvatFeri only.
    const OutputEvent out1 = controller.ProcessInput(MakeKeyDown(0x4A));
    Expect(out1.action == OutputAction::UpdateComposition && out1.compositionText == u"ক",
           "ProvatFeri receives input and holds pending composition");
    Expect(provatPtr->GetKeysProcessed() == 1 && bijoyPtr->GetKeysProcessed() == 0 &&
               englishPtr->GetKeysProcessed() == 0,
           "Input routed exclusively to ProvatFeri");

    // Switch via Ctrl + Alt + B hotkey -> must flush ProvatFeri BEFORE activating Bijoy52.
    const ModifierFlags ctrlAlt = ModifierFlags::Ctrl | ModifierFlags::Alt;
    const OutputEvent switchOut = controller.ProcessInput(MakeKeyDown(HotkeyManager::kVirtualKeyB, ctrlAlt));
    Expect(switchOut.consumed && switchOut.requestedEngine == EngineId::Bijoy52,
           "Ctrl+Alt+B switches active engine to Bijoy52");
    Expect(switchOut.action == OutputAction::CommitText && switchOut.commitText == u"ক",
           "Pending ProvatFeri composition flushed (committed) during switch");
    Expect(!provatPtr->HasPendingComposition() && !bijoyPtr->HasPendingComposition(),
           "No composition leaked into Bijoy52");
    Expect(provatPtr->GetState() == EngineState::Inactive &&
               bijoyPtr->GetState() == EngineState::Active &&
               englishPtr->GetState() == EngineState::Initialized,
           "Exactly one engine Active after switching to Bijoy52");

    // Feed key into Bijoy52, then switch with Cancel mode to English.
    (void)controller.ProcessInput(MakeKeyDown(0x4B));
    Expect(bijoyPtr->HasPendingComposition(), "Bijoy52 has pending composition");

    const SwitchResult cancelSwitch =
        controller.SwitchEngine(EngineId::English, CompositionFlushMode::Cancel);
    Expect(cancelSwitch.IsOk() && cancelSwitch.hadPendingComposition,
           "Cancel switch reports pending composition was flushed");
    Expect(cancelSwitch.flushOutput.action == OutputAction::CancelComposition,
           "Cancel flush emits CancelComposition");
    Expect(!bijoyPtr->HasPendingComposition() && !englishPtr->HasPendingComposition(),
           "Bijoy52 composition canceled without leaking to English");
    Expect(controller.GetActiveEngineId() == EngineId::English, "English is now active");
    Expect(bijoyPtr->GetLastFlushMode() == CompositionFlushMode::Cancel,
           "Bijoy52 received Cancel flush mode");

    // Re-switching to already active engine is a clean no-op.
    const SwitchResult noopSwitch = controller.SwitchEngine(EngineId::English);
    Expect(noopSwitch.IsOk() && !noopSwitch.hadPendingComposition,
           "Switching to already active engine succeeds as no-op");
    Expect(englishPtr->GetActivateCount() == 1, "English not reactivated redundantly");

    // Suspend & Resume cycle.
    (void)controller.ProcessInput(MakeKeyDown(0x41));
    OutputEvent suspendFlush;
    Expect(controller.Suspend(CompositionFlushMode::Commit, &suspendFlush).IsOk(),
           "Suspend succeeds");
    Expect(suspendFlush.action == OutputAction::CommitText && suspendFlush.commitText == u"E",
           "Suspend flushes active composition");
    Expect(controller.GetActiveEngineId() == EngineId::None,
           "No engine active while suspended");
    Expect(!controller.ProcessInput(MakeKeyDown(0x42)).consumed,
           "Input passes through while suspended");
    Expect(controller.Resume().IsOk() && controller.GetActiveEngineId() == EngineId::English,
           "Resume restores previously active engine");

    controller.Shutdown();
    Expect(controller.GetControllerState() == ControllerState::Shutdown &&
               controller.GetActiveEngineId() == EngineId::None,
           "Shutdown deactivates engine and updates state");
}

void TestHotkeyRulesAndAltGrSafety() {
    using namespace probhat_feri;

    HotkeyManager manager;
    Expect(manager.RegisterDefaultBindings().IsOk(), "Default hotkeys register cleanly");

    const ModifierFlags ctrlAlt = ModifierFlags::Ctrl | ModifierFlags::Alt;
    Expect(manager.MatchHotkey(MakeKeyDown(HotkeyManager::kVirtualKeyP, ctrlAlt)) ==
               EngineId::ProvatFeri,
           "Ctrl+Alt+P matches ProvatFeri");
    Expect(manager.MatchHotkey(MakeKeyDown(HotkeyManager::kVirtualKeyB, ctrlAlt)) ==
               EngineId::Bijoy52,
           "Ctrl+Alt+B matches Bijoy52");
    Expect(manager.MatchHotkey(MakeKeyDown(HotkeyManager::kVirtualKeyE, ctrlAlt)) ==
               EngineId::English,
           "Ctrl+Alt+E matches English");

    // CapsLock / NumLock should not prevent hotkey matching.
    Expect(manager.MatchHotkey(MakeKeyDown(
               HotkeyManager::kVirtualKeyP,
               ctrlAlt | ModifierFlags::CapsLock | ModifierFlags::NumLock)) ==
               EngineId::ProvatFeri,
           "CapsLock and NumLock ignored when matching chord");

    // AltGr must NOT trigger Ctrl+Alt engine switching.
    Expect(manager.MatchHotkey(MakeKeyDown(
               HotkeyManager::kVirtualKeyP, ctrlAlt | ModifierFlags::AltGr)) == EngineId::None,
           "AltGr suppresses Ctrl+Alt hotkey match");

    // Key repeat and KeyUp must NOT trigger engine switching.
    Expect(manager.MatchHotkey(MakeKeyDown(HotkeyManager::kVirtualKeyP, ctrlAlt, true)) ==
               EngineId::None,
           "Key repeat ignored for hotkey match");
    InputEvent keyUp = MakeKeyDown(HotkeyManager::kVirtualKeyP, ctrlAlt);
    keyUp.eventType = KeyEventType::KeyUp;
    Expect(manager.MatchHotkey(keyUp) == EngineId::None, "KeyUp ignored for hotkey match");

    // Duplicate registration / occupied chord must report Conflict without silent override.
    Expect(manager.RegisterBinding(HotkeyBinding{
               EngineId::ProvatFeri, ctrlAlt, 0x51, "Ctrl + Alt + Q"}).code ==
               StatusCode::Conflict,
           "Duplicate engine hotkey rejected");
    Expect(manager.UnregisterBinding(EngineId::English).IsOk(), "Unregister English hotkey");
    Expect(manager.RegisterBinding(HotkeyBinding{
               EngineId::English, ctrlAlt, HotkeyManager::kVirtualKeyP, "Ctrl + Alt + P"}).code ==
               StatusCode::Conflict,
           "Conflicting chord with ProvatFeri rejected");

    // External backend conflict must propagate without silently changing binding.
    TestHotkeyBackend occupiedBackend(EngineId::Bijoy52);
    HotkeyManager backendManager(&occupiedBackend);
    Expect(backendManager.RegisterDefaultBindings().code == StatusCode::Conflict,
           "Occupied OS hotkey reported as Conflict");
    Expect(!backendManager.HasBinding(EngineId::Bijoy52),
           "Conflicting binding was not registered or silently remapped");
}

void TestActivationFailureDoesNotLeaveDualActive() {
    using namespace probhat_feri;

    Controller controller;
    Expect(controller.RegisterEngine(std::make_unique<TestEngine>(EngineId::English, u"E", false)).IsOk(),
           "Register English");
    Expect(controller.RegisterEngine(std::make_unique<TestEngine>(EngineId::Bijoy52, u"ব", true)).IsOk(),
           "Register failing Bijoy52");
    Expect(controller.Initialize(EngineId::English, false).IsOk(), "Initialize with English");

    const SwitchResult failedSwitch = controller.SwitchEngine(EngineId::Bijoy52);
    Expect(!failedSwitch.IsOk(), "Switch to failing engine returns error");
    Expect(controller.GetActiveEngineId() == EngineId::None,
           "Failed activation leaves no engine active (safe state)");
    Expect(controller.GetStateManager().GetEngineState(EngineId::English) == EngineState::Inactive,
           "Previous engine was cleanly deactivated");
    Expect(controller.GetStateManager().GetEngineState(EngineId::Bijoy52) == EngineState::Error,
           "Failing engine marked in Error state");
}

}  // namespace

int main() {
    TestRegistrationAndInitialization();
    TestExclusiveSwitchingAndCompositionIsolation();
    TestHotkeyRulesAndAltGrSafety();
    TestActivationFailureDoesNotLeaveDualActive();

    if (g_failures != 0) {
        std::cerr << "MainControllerTests failed with " << g_failures << " failure(s).\n";
        return 1;
    }

    std::cout << "MainControllerTests passed (0 failures).\n";
    return 0;
}
