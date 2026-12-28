#include "Controller.h"

#include <utility>

namespace probhat_feri {

namespace {

class SwitchScopeGuard {
public:
    explicit SwitchScopeGuard(StateManager& stateManager) noexcept
        : stateManager_(stateManager), acquired_(stateManager.BeginSwitch()) {}

    ~SwitchScopeGuard() noexcept {
        if (acquired_) {
            stateManager_.EndSwitch();
        }
    }

    SwitchScopeGuard(const SwitchScopeGuard&) = delete;
    SwitchScopeGuard& operator=(const SwitchScopeGuard&) = delete;

    [[nodiscard]] bool Acquired() const noexcept { return acquired_; }

private:
    StateManager& stateManager_;
    bool acquired_ = false;
};

}  // namespace

Controller::Controller(IHotkeyBackend* hotkeyBackend, CompositionFlushMode defaultFlushMode)
    : hotkeyManager_(hotkeyBackend),
      inputRouter_(stateManager_, engineManager_, hotkeyManager_),
      defaultFlushMode_(defaultFlushMode) {}

Status Controller::RegisterEngine(std::unique_ptr<IEngine> engine) {
    if (!engine) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Cannot register a null engine.");
    }

    const EngineId id = engine->GetId();
    const Status status = engineManager_.RegisterEngine(std::move(engine));
    if (status.IsOk()) {
        stateManager_.SetEngineState(id, EngineState::Uninitialized);
    }
    stateManager_.SetLastStatus(status);
    return status;
}

Status Controller::Initialize(EngineId initialEngine, bool registerDefaultHotkeys) {
    const ControllerState current = stateManager_.GetControllerState();
    if (current == ControllerState::Ready) {
        return Status::MakeError(
            StatusCode::AlreadyInitialized, "Controller is already initialized.");
    }

    const Status initStatus = engineManager_.InitializeAll();
    if (!initStatus.IsOk()) {
        stateManager_.SetLastStatus(initStatus);
        return initStatus;
    }

    for (const EngineId id : engineManager_.GetRegisteredEngineIds()) {
        const IEngine* engine = engineManager_.FindEngine(id);
        stateManager_.SetEngineState(
            id, engine != nullptr ? engine->GetState() : EngineState::Error);
    }

    if (registerDefaultHotkeys) {
        const Status hotkeyStatus = hotkeyManager_.RegisterDefaultBindings();
        if (!hotkeyStatus.IsOk()) {
            stateManager_.SetLastStatus(hotkeyStatus);
            return hotkeyStatus;
        }
    }

    stateManager_.SetControllerState(ControllerState::Ready);

    if (initialEngine != EngineId::None) {
        const SwitchResult switchResult = SwitchEngine(initialEngine, CompositionFlushMode::Cancel);
        if (!switchResult.IsOk()) {
            stateManager_.SetLastStatus(switchResult.status);
            return switchResult.status;
        }
    }

    const Status ok = Status::Ok();
    stateManager_.SetLastStatus(ok);
    return ok;
}

void Controller::Shutdown() {
    if (stateManager_.GetControllerState() == ControllerState::Shutdown) {
        return;
    }

    {
        SwitchScopeGuard guard(stateManager_);
        const EngineId activeId = stateManager_.GetActiveEngineId();
        if (activeId != EngineId::None) {
            if (IEngine* active = engineManager_.FindEngine(activeId); active != nullptr) {
                if (active->HasPendingComposition()) {
                    (void)active->FlushComposition(CompositionFlushMode::Cancel);
                }
                (void)active->Deactivate();
                stateManager_.SetEngineState(activeId, active->GetState());
            }
            stateManager_.SetActiveEngineId(EngineId::None);
        }
    }

    hotkeyManager_.Clear();
    engineManager_.ResetAllEngines();
    suspendedEngineId_ = EngineId::None;
    stateManager_.SetControllerState(ControllerState::Shutdown);
    stateManager_.SetLastStatus(Status::Ok());
}

Status Controller::Suspend(CompositionFlushMode flushMode, OutputEvent* flushOutput) {
    if (stateManager_.GetControllerState() != ControllerState::Ready) {
        return Status::MakeError(
            StatusCode::NotInitialized, "Controller must be Ready before suspending.");
    }

    SwitchScopeGuard guard(stateManager_);
    if (!guard.Acquired()) {
        return Status::MakeError(
            StatusCode::Conflict, "Cannot suspend while an engine switch is in progress.");
    }

    suspendedEngineId_ = stateManager_.GetActiveEngineId();
    if (suspendedEngineId_ != EngineId::None) {
        if (IEngine* active = engineManager_.FindEngine(suspendedEngineId_); active != nullptr) {
            if (active->HasPendingComposition()) {
                OutputEvent flushed = active->FlushComposition(flushMode);
                if (flushOutput != nullptr) {
                    *flushOutput = std::move(flushed);
                }
            }
            const Status deactivateStatus = active->Deactivate();
            stateManager_.SetEngineState(suspendedEngineId_, active->GetState());
            if (!deactivateStatus.IsOk()) {
                stateManager_.SetActiveEngineId(EngineId::None);
                stateManager_.SetControllerState(ControllerState::Suspended);
                stateManager_.SetLastStatus(deactivateStatus);
                return deactivateStatus;
            }
        }
        stateManager_.SetActiveEngineId(EngineId::None);
    }

    stateManager_.SetControllerState(ControllerState::Suspended);
    const Status ok = Status::Ok();
    stateManager_.SetLastStatus(ok);
    return ok;
}

Status Controller::Resume() {
    if (stateManager_.GetControllerState() != ControllerState::Suspended) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Controller is not suspended.");
    }

    stateManager_.SetControllerState(ControllerState::Ready);

    if (suspendedEngineId_ != EngineId::None) {
        const EngineId toRestore = suspendedEngineId_;
        suspendedEngineId_ = EngineId::None;
        const SwitchResult result = SwitchEngine(toRestore, CompositionFlushMode::Cancel);
        stateManager_.SetLastStatus(result.status);
        return result.status;
    }

    const Status ok = Status::Ok();
    stateManager_.SetLastStatus(ok);
    return ok;
}

SwitchResult Controller::SwitchEngine(EngineId targetEngine) {
    return SwitchEngine(targetEngine, defaultFlushMode_);
}

SwitchResult Controller::SwitchEngine(EngineId targetEngine, CompositionFlushMode flushMode) {
    SwitchResult result;
    result.previousEngine = stateManager_.GetActiveEngineId();
    result.activeEngine = result.previousEngine;

    if (stateManager_.GetControllerState() != ControllerState::Ready) {
        result.status = Status::MakeError(
            StatusCode::NotInitialized, "Controller is not ready for engine switching.");
        stateManager_.SetLastStatus(result.status);
        return result;
    }

    if (targetEngine == EngineId::None) {
        result.status = Status::MakeError(
            StatusCode::InvalidArgument, "Target engine cannot be EngineId::None.");
        stateManager_.SetLastStatus(result.status);
        return result;
    }

    IEngine* target = engineManager_.FindEngine(targetEngine);
    if (target == nullptr) {
        result.status = Status::MakeError(
            StatusCode::NotFound,
            "Target engine is not registered: " + std::string(EngineIdToEnglishName(targetEngine)));
        stateManager_.SetLastStatus(result.status);
        return result;
    }

    if (result.previousEngine == targetEngine && target->GetState() == EngineState::Active) {
        result.status = Status::Ok();
        result.activeEngine = targetEngine;
        stateManager_.SetLastStatus(result.status);
        return result;
    }

    SwitchScopeGuard guard(stateManager_);
    if (!guard.Acquired()) {
        result.status = Status::MakeError(
            StatusCode::Conflict, "An engine switch is already in progress.");
        stateManager_.SetLastStatus(result.status);
        return result;
    }

    // Step 1 & 2: Safely flush pending composition and deactivate previous engine
    // so no unfinished composition buffer can leak into the newly selected engine.
    if (result.previousEngine != EngineId::None) {
        IEngine* previous = engineManager_.FindEngine(result.previousEngine);
        if (previous != nullptr) {
            if (previous->HasPendingComposition()) {
                result.hadPendingComposition = true;
                result.flushOutput = previous->FlushComposition(flushMode);
            }
            const Status deactivateStatus = previous->Deactivate();
            if (!deactivateStatus.IsOk()) {
                previous->ResetState();
                stateManager_.SetEngineState(result.previousEngine, EngineState::Error);
            } else {
                stateManager_.SetEngineState(result.previousEngine, previous->GetState());
            }
        }
        stateManager_.SetActiveEngineId(EngineId::None);
        result.activeEngine = EngineId::None;
    }

    // Step 3: Ensure target engine is initialized, then activate exclusively.
    if (target->GetState() == EngineState::Uninitialized) {
        const Status initStatus = target->Initialize();
        if (!initStatus.IsOk()) {
            stateManager_.SetEngineState(targetEngine, EngineState::Error);
            result.status = initStatus;
            stateManager_.SetLastStatus(result.status);
            return result;
        }
        stateManager_.SetEngineState(targetEngine, target->GetState());
    }

    const Status activateStatus = target->Activate();
    if (!activateStatus.IsOk()) {
        stateManager_.SetEngineState(targetEngine, target->GetState());
        result.status = activateStatus;
        stateManager_.SetLastStatus(result.status);
        return result;
    }

    stateManager_.SetEngineState(targetEngine, target->GetState());
    stateManager_.SetActiveEngineId(targetEngine);
    result.activeEngine = targetEngine;
    result.status = Status::Ok();
    stateManager_.SetLastStatus(result.status);
    return result;
}

OutputEvent Controller::ProcessInput(const InputEvent& input) {
    OutputEvent routed = inputRouter_.Route(input);
    if (routed.action != OutputAction::SwitchEngineRequest) {
        return routed;
    }

    const SwitchResult switchResult = SwitchEngine(routed.requestedEngine, defaultFlushMode_);
    if (!switchResult.IsOk()) {
        routed.status = switchResult.status;
        return routed;
    }

    // If the previous engine flushed a pending composition during the switch,
    // surface that flush event alongside the requestedEngine identifier.
    if (switchResult.hadPendingComposition) {
        OutputEvent combined = switchResult.flushOutput;
        combined.consumed = true;
        combined.requestedEngine = switchResult.activeEngine;
        combined.status = switchResult.status;
        return combined;
    }

    routed.status = switchResult.status;
    return routed;
}

OutputEvent Controller::FlushActiveComposition(CompositionFlushMode flushMode) {
    const EngineId activeId = stateManager_.GetActiveEngineId();
    if (activeId == EngineId::None) {
        return OutputEvent::PassThrough();
    }

    IEngine* active = engineManager_.FindEngine(activeId);
    if (active == nullptr || !active->HasPendingComposition()) {
        return OutputEvent::PassThrough();
    }

    return active->FlushComposition(flushMode);
}

void Controller::SetDefaultFlushMode(CompositionFlushMode flushMode) noexcept {
    defaultFlushMode_ = flushMode;
}

CompositionFlushMode Controller::GetDefaultFlushMode() const noexcept {
    return defaultFlushMode_;
}

ControllerState Controller::GetControllerState() const noexcept {
    return stateManager_.GetControllerState();
}

EngineId Controller::GetActiveEngineId() const noexcept {
    return stateManager_.GetActiveEngineId();
}

StateManager& Controller::GetStateManager() noexcept {
    return stateManager_;
}

const StateManager& Controller::GetStateManager() const noexcept {
    return stateManager_;
}

EngineManager& Controller::GetEngineManager() noexcept {
    return engineManager_;
}

const EngineManager& Controller::GetEngineManager() const noexcept {
    return engineManager_;
}

HotkeyManager& Controller::GetHotkeyManager() noexcept {
    return hotkeyManager_;
}

const HotkeyManager& Controller::GetHotkeyManager() const noexcept {
    return hotkeyManager_;
}

}  // namespace probhat_feri
