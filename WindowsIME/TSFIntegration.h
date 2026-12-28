#pragma once

#include "CommonTypes.h"
#include "CompositionManager.h"
#include "Controller.h"
#include "InputEvent.h"
#include "OutputEvent.h"

#include <cstdint>

#ifdef _WIN32
#include <windows.h>
#include <msctf.h>
#endif

namespace probhat_feri::ime {

// OS-independent snapshot of a Windows key event, testable without Win32 hooks.
struct KeySnapshot {
    std::uint32_t virtualKey = 0;
    std::uint32_t scanCode = 0;
    bool isKeyDown = true;
    bool isExtendedKey = false;
    bool isRepeat = false;
    bool shiftDown = false;
    bool leftCtrlDown = false;
    bool rightCtrlDown = false;
    bool leftAltDown = false;
    bool rightAltDown = false;
    bool metaDown = false;
    bool capsLockOn = false;
    bool numLockOn = false;
    bool rightAltActsAsAltGr = false;
    char16_t unicodeHint = 0;
    std::uint64_t timestampMs = 0;
};

// Converts a KeySnapshot into a normalized InputEvent, respecting AltGr rules.
[[nodiscard]] InputEvent BuildInputEvent(const KeySnapshot& snapshot) noexcept;

// Coordinates between the Windows TSF COM layer (TextService) and the central
// MainController::Controller. Keeps engine logic decoupled from TSF details.
class TSFIntegration {
public:
    TSFIntegration();

    TSFIntegration(const TSFIntegration&) = delete;
    TSFIntegration& operator=(const TSFIntegration&) = delete;

    Status Initialize();
    void Shutdown();

    // Non-mutating key check used by ITfKeyEventSink::OnTestKeyDown.
    [[nodiscard]] bool ShouldEatKey(const InputEvent& input) const noexcept;

    [[nodiscard]] Controller& GetController() noexcept;
    [[nodiscard]] const Controller& GetController() const noexcept;

#ifdef _WIN32
    static KeySnapshot CaptureWindowsKeySnapshot(WPARAM wParam,
                                                 LPARAM lParam,
                                                 bool isKeyDown) noexcept;

    HRESULT HandleKeyEvent(ITfContext* context,
                           TfClientId clientId,
                           ITfCompositionSink* sink,
                           const InputEvent& input,
                           BOOL* outEaten);

    HRESULT ApplyOutputEvent(ITfContext* context,
                             TfClientId clientId,
                             ITfCompositionSink* sink,
                             const OutputEvent& output);

    HRESULT FlushPendingComposition(ITfContext* context,
                                    TfClientId clientId,
                                    CompositionFlushMode mode);

    void OnCompositionTerminated(ITfComposition* terminated) noexcept;
    void ResetLocalComposition() noexcept;

    [[nodiscard]] CompositionManager& GetCompositionManager() noexcept;
    [[nodiscard]] const CompositionManager& GetCompositionManager() const noexcept;
#endif

private:
    Controller controller_;
#ifdef _WIN32
    CompositionManager compositionManager_;
#endif
};

}  // namespace probhat_feri::ime
