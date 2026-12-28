#include "TSFIntegration.h"

#ifdef _WIN32
#include "EditSession.h"
#include "TextStore.h"
#endif

namespace probhat_feri::ime {

InputEvent BuildInputEvent(const KeySnapshot& snapshot) noexcept {
    InputEvent event;
    event.virtualKey = snapshot.virtualKey;
    event.scanCode = snapshot.scanCode;
    event.eventType = snapshot.isKeyDown ? KeyEventType::KeyDown : KeyEventType::KeyUp;
    event.isExtendedKey = snapshot.isExtendedKey;
    event.isRepeat = snapshot.isRepeat;
    event.unicodeHint = snapshot.unicodeHint;
    event.timestampMs = snapshot.timestampMs;

    ModifierFlags mods = ModifierFlags::None;
    if (snapshot.shiftDown) {
        mods |= ModifierFlags::Shift;
    }
    if (snapshot.leftCtrlDown || snapshot.rightCtrlDown) {
        mods |= ModifierFlags::Ctrl;
    }
    if (snapshot.leftAltDown || snapshot.rightAltDown) {
        mods |= ModifierFlags::Alt;
    }
    if (snapshot.metaDown) {
        mods |= ModifierFlags::Meta;
    }
    // On international Windows layouts, AltGr sends LCtrl + RAlt.
    if (snapshot.rightAltActsAsAltGr ||
        (snapshot.leftCtrlDown && snapshot.rightAltDown && !snapshot.rightCtrlDown && !snapshot.leftAltDown)) {
        mods |= ModifierFlags::AltGr;
    }
    if (snapshot.capsLockOn) {
        mods |= ModifierFlags::CapsLock;
    }
    if (snapshot.numLockOn) {
        mods |= ModifierFlags::NumLock;
    }

    event.modifiers = mods;
    return event;
}

TSFIntegration::TSFIntegration() = default;

Status TSFIntegration::Initialize() {
    // Register default hotkeys; engines will be registered in Phases 04-06.
    return controller_.Initialize(EngineId::None, true);
}

void TSFIntegration::Shutdown() {
#ifdef _WIN32
    compositionManager_.ReleaseLocal();
#endif
    controller_.Shutdown();
}

bool TSFIntegration::ShouldEatKey(const InputEvent& input) const noexcept {
    if (controller_.GetControllerState() != ControllerState::Ready ||
        controller_.GetStateManager().IsSwitching()) {
        return false;
    }

    // Never mutate state in ShouldEatKey (called by OnTestKeyDown).
    if (controller_.GetHotkeyManager().MatchHotkey(input) != EngineId::None) {
        return true;
    }

    // Until an engine is active (Phases 04-06), pass non-hotkey keys through untouched.
    const EngineId activeId = controller_.GetActiveEngineId();
    if (activeId == EngineId::None) {
        return false;
    }

    // Preserve system/application shortcut chords when not matched as IME hotkeys.
    if (input.IsCtrlPressed() || input.IsAltPressed() ||
        HasModifier(input.modifiers, ModifierFlags::Meta)) {
        return false;
    }

    return input.IsKeyDown();
}

Controller& TSFIntegration::GetController() noexcept {
    return controller_;
}

const Controller& TSFIntegration::GetController() const noexcept {
    return controller_;
}

#ifdef _WIN32

namespace {

[[nodiscard]] bool IsKeyDownNow(int virtualKey) noexcept {
    return (GetKeyState(virtualKey) & 0x8000) != 0;
}

[[nodiscard]] bool IsToggleOnNow(int virtualKey) noexcept {
    return (GetKeyState(virtualKey) & 0x0001) != 0;
}

}  // namespace

KeySnapshot TSFIntegration::CaptureWindowsKeySnapshot(WPARAM wParam,
                                                    LPARAM lParam,
                                                    bool isKeyDown) noexcept {
    KeySnapshot snapshot;
    snapshot.virtualKey = static_cast<std::uint32_t>(wParam);
    snapshot.scanCode = static_cast<std::uint32_t>((lParam >> 16) & 0xFF);
    snapshot.isKeyDown = isKeyDown;
    snapshot.isExtendedKey = (lParam & (1LL << 24)) != 0;
    snapshot.isRepeat = isKeyDown && ((lParam & (1LL << 30)) != 0);
    snapshot.shiftDown = IsKeyDownNow(VK_SHIFT);
    snapshot.leftCtrlDown = IsKeyDownNow(VK_LCONTROL);
    snapshot.rightCtrlDown = IsKeyDownNow(VK_RCONTROL);
    snapshot.leftAltDown = IsKeyDownNow(VK_LMENU);
    snapshot.rightAltDown = IsKeyDownNow(VK_RMENU);
    snapshot.metaDown = IsKeyDownNow(VK_LWIN) || IsKeyDownNow(VK_RWIN);
    snapshot.capsLockOn = IsToggleOnNow(VK_CAPITAL);
    snapshot.numLockOn = IsToggleOnNow(VK_NUMLOCK);
    snapshot.timestampMs = static_cast<std::uint64_t>(GetTickCount64());
    return snapshot;
}

HRESULT TSFIntegration::HandleKeyEvent(ITfContext* context,
                                       TfClientId clientId,
                                       ITfCompositionSink* sink,
                                       const InputEvent& input,
                                       BOOL* outEaten) {
    if (outEaten != nullptr) {
        *outEaten = FALSE;
    }

    const OutputEvent output = controller_.ProcessInput(input);
    if (outEaten != nullptr) {
        *outEaten = output.consumed ? TRUE : FALSE;
    }

    if (!output.consumed) {
        return S_OK;
    }

    return ApplyOutputEvent(context, clientId, sink, output);
}

HRESULT TSFIntegration::ApplyOutputEvent(ITfContext* context,
                                         TfClientId clientId,
                                         ITfCompositionSink* sink,
                                         const OutputEvent& output) {
    if (context == nullptr) {
        return E_INVALIDARG;
    }

    if (output.action == OutputAction::PassThrough ||
        output.action == OutputAction::ConsumeOnly ||
        output.action == OutputAction::SwitchEngineRequest) {
        return S_OK;
    }

    HRESULT hrSession = S_OK;
    const HRESULT hr = EditSession::Request(
        context,
        clientId,
        TF_ES_SYNC | TF_ES_READWRITE,
        [this, context, sink, output](TfEditCookie ec) -> HRESULT {
            switch (output.action) {
                case OutputAction::CommitText:
                case OutputAction::CommitAndClearComposition:
                    return compositionManager_.Commit(context, ec, output.commitText);
                case OutputAction::UpdateComposition:
                    return compositionManager_.StartOrUpdate(
                        context, ec, sink, output.compositionText, output.caretPosition);
                case OutputAction::CancelComposition:
                    return compositionManager_.Cancel(context, ec);
                case OutputAction::ReplaceBeforeCaret:
                    return TextStore::ReplaceBeforeCaret(
                        context, ec, output.deleteBeforeCaret, output.commitText);
                case OutputAction::PassThrough:
                case OutputAction::ConsumeOnly:
                case OutputAction::SwitchEngineRequest:
                default:
                    return S_OK;
            }
        },
        &hrSession);

    return FAILED(hr) ? hr : hrSession;
}

HRESULT TSFIntegration::FlushPendingComposition(ITfContext* context,
                                                TfClientId clientId,
                                                CompositionFlushMode mode) {
    const OutputEvent flushed = controller_.FlushActiveComposition(mode);
    if (context == nullptr) {
        compositionManager_.ReleaseLocal();
        return S_OK;
    }

    if (!compositionManager_.IsComposing() && !flushed.consumed) {
        return S_OK;
    }

    if (flushed.consumed) {
        return ApplyOutputEvent(context, clientId, nullptr, flushed);
    }

    const OutputEvent fallback =
        (mode == CompositionFlushMode::Cancel)
            ? OutputEvent::CancelCompositionEvent()
            : OutputEvent::Commit(compositionManager_.GetText());
    return ApplyOutputEvent(context, clientId, nullptr, fallback);
}

void TSFIntegration::OnCompositionTerminated(ITfComposition* terminated) noexcept {
    compositionManager_.OnCompositionTerminated(terminated);
    (void)controller_.FlushActiveComposition(CompositionFlushMode::Cancel);
}

void TSFIntegration::ResetLocalComposition() noexcept {
    compositionManager_.ReleaseLocal();
}

CompositionManager& TSFIntegration::GetCompositionManager() noexcept {
    return compositionManager_;
}

const CompositionManager& TSFIntegration::GetCompositionManager() const noexcept {
    return compositionManager_;
}

#endif  // _WIN32

}  // namespace probhat_feri::ime
