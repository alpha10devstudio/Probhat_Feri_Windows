#pragma once

#include "CommonTypes.h"
#include "EngineInterface.h"
#include "EngineManager.h"
#include "HotkeyManager.h"
#include "InputEvent.h"
#include "InputRouter.h"
#include "OutputEvent.h"
#include "StateManager.h"

#include <memory>

namespace probhat_feri {

struct SwitchResult {
    Status status = Status::Ok();
    EngineId previousEngine = EngineId::None;
    EngineId activeEngine = EngineId::None;
    bool hadPendingComposition = false;
    OutputEvent flushOutput = OutputEvent::PassThrough();

    [[nodiscard]] bool IsOk() const noexcept {
        return status.IsOk();
    }
};

// Central coordinator for PROBHAT FERI WINDOWS.
// Owns engine registration, lifecycle, exclusive active-engine state,
// hotkey matching, safe engine switching, and single-engine input routing.
class Controller {
public:
    explicit Controller(IHotkeyBackend* hotkeyBackend = nullptr,
                        CompositionFlushMode defaultFlushMode = CompositionFlushMode::Commit);

    Controller(const Controller&) = delete;
    Controller& operator=(const Controller&) = delete;

    Status RegisterEngine(std::unique_ptr<IEngine> engine);

    Status Initialize(EngineId initialEngine = EngineId::None,
                      bool registerDefaultHotkeys = true);

    void Shutdown();

    Status Suspend(CompositionFlushMode flushMode = CompositionFlushMode::Commit,
                   OutputEvent* flushOutput = nullptr);
    Status Resume();

    SwitchResult SwitchEngine(EngineId targetEngine);
    SwitchResult SwitchEngine(EngineId targetEngine, CompositionFlushMode flushMode);

    [[nodiscard]] OutputEvent ProcessInput(const InputEvent& input);
    [[nodiscard]] OutputEvent FlushActiveComposition(CompositionFlushMode flushMode);

    void SetDefaultFlushMode(CompositionFlushMode flushMode) noexcept;
    [[nodiscard]] CompositionFlushMode GetDefaultFlushMode() const noexcept;

    [[nodiscard]] ControllerState GetControllerState() const noexcept;
    [[nodiscard]] EngineId GetActiveEngineId() const noexcept;

    [[nodiscard]] StateManager& GetStateManager() noexcept;
    [[nodiscard]] const StateManager& GetStateManager() const noexcept;

    [[nodiscard]] EngineManager& GetEngineManager() noexcept;
    [[nodiscard]] const EngineManager& GetEngineManager() const noexcept;

    [[nodiscard]] HotkeyManager& GetHotkeyManager() noexcept;
    [[nodiscard]] const HotkeyManager& GetHotkeyManager() const noexcept;

private:
    StateManager stateManager_;
    EngineManager engineManager_;
    HotkeyManager hotkeyManager_;
    InputRouter inputRouter_;
    CompositionFlushMode defaultFlushMode_ = CompositionFlushMode::Commit;
    EngineId suspendedEngineId_ = EngineId::None;
};

}  // namespace probhat_feri
