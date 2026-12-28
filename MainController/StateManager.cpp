#include "StateManager.h"

#include <utility>

namespace probhat_feri {

ControllerState StateManager::GetControllerState() const noexcept {
    return controllerState_;
}

void StateManager::SetControllerState(ControllerState state) noexcept {
    controllerState_ = state;
}

EngineId StateManager::GetActiveEngineId() const noexcept {
    return activeEngineId_;
}

void StateManager::SetActiveEngineId(EngineId engineId) {
    if (activeEngineId_ == engineId) {
        return;
    }

    const EngineId previous = activeEngineId_;
    activeEngineId_ = engineId;

    if (onActiveEngineChanged_) {
        onActiveEngineChanged_(previous, activeEngineId_);
    }
}

EngineState StateManager::GetEngineState(EngineId engineId) const noexcept {
    const auto it = engineStates_.find(engineId);
    if (it == engineStates_.end()) {
        return EngineState::Uninitialized;
    }
    return it->second;
}

void StateManager::SetEngineState(EngineId engineId, EngineState state) {
    if (engineId == EngineId::None) {
        return;
    }
    engineStates_[engineId] = state;
}

bool StateManager::IsSwitching() const noexcept {
    return isSwitching_;
}

bool StateManager::BeginSwitch() noexcept {
    if (isSwitching_) {
        return false;
    }
    isSwitching_ = true;
    return true;
}

void StateManager::EndSwitch() noexcept {
    isSwitching_ = false;
}

const Status& StateManager::GetLastStatus() const noexcept {
    return lastStatus_;
}

void StateManager::SetLastStatus(Status status) {
    lastStatus_ = std::move(status);
}

void StateManager::SetActiveEngineChangedCallback(ActiveEngineChangedCallback callback) {
    onActiveEngineChanged_ = std::move(callback);
}

void StateManager::Reset() noexcept {
    controllerState_ = ControllerState::Uninitialized;
    activeEngineId_ = EngineId::None;
    engineStates_.clear();
    isSwitching_ = false;
    lastStatus_ = Status::Ok();
}

}  // namespace probhat_feri
