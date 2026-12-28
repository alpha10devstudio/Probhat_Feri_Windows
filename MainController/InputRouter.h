#pragma once

#include "EngineManager.h"
#include "HotkeyManager.h"
#include "InputEvent.h"
#include "OutputEvent.h"
#include "StateManager.h"

namespace probhat_feri {

// Routes each input event either to a matching engine-switching hotkey request
// or exclusively to the single currently active input engine.
class InputRouter {
public:
    InputRouter(StateManager& stateManager,
                EngineManager& engineManager,
                HotkeyManager& hotkeyManager) noexcept;

    [[nodiscard]] OutputEvent Route(const InputEvent& input);

private:
    StateManager& stateManager_;
    EngineManager& engineManager_;
    HotkeyManager& hotkeyManager_;
};

}  // namespace probhat_feri
