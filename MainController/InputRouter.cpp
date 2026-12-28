#include "InputRouter.h"

namespace probhat_feri {

InputRouter::InputRouter(StateManager& stateManager,
                         EngineManager& engineManager,
                         HotkeyManager& hotkeyManager) noexcept
    : stateManager_(stateManager),
      engineManager_(engineManager),
      hotkeyManager_(hotkeyManager) {}

OutputEvent InputRouter::Route(const InputEvent& input) {
    // Do not process input while uninitialized, suspended, shut down, or mid-switch.
    if (stateManager_.GetControllerState() != ControllerState::Ready ||
        stateManager_.IsSwitching()) {
        return OutputEvent::PassThrough();
    }

    // Check configured engine-switching shortcuts before forwarding to an engine.
    const EngineId requestedEngine = hotkeyManager_.MatchHotkey(input);
    if (requestedEngine != EngineId::None) {
        OutputEvent event;
        event.consumed = true;
        event.action = OutputAction::SwitchEngineRequest;
        event.requestedEngine = requestedEngine;
        return event;
    }

    // Exclusively dispatch to the single active engine.
    const EngineId activeId = stateManager_.GetActiveEngineId();
    if (activeId == EngineId::None) {
        return OutputEvent::PassThrough();
    }

    IEngine* activeEngine = engineManager_.FindEngine(activeId);
    if (activeEngine == nullptr || activeEngine->GetState() != EngineState::Active) {
        return OutputEvent::PassThrough();
    }

    return activeEngine->ProcessKey(input);
}

}  // namespace probhat_feri
