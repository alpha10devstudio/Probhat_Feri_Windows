#pragma once

#include "CommonTypes.h"

#include <functional>
#include <unordered_map>

namespace probhat_feri {

enum class ControllerState : std::uint8_t {
    Uninitialized = 0,
    Ready = 1,
    Suspended = 2,
    Shutdown = 3
};

using ActiveEngineChangedCallback = std::function<void(EngineId previous, EngineId current)>;

// Tracks controller lifecycle state, the single active engine ID, per-engine
// runtime states, and re-entrancy protection during engine switching.
class StateManager {
public:
    StateManager() = default;

    [[nodiscard]] ControllerState GetControllerState() const noexcept;
    void SetControllerState(ControllerState state) noexcept;

    [[nodiscard]] EngineId GetActiveEngineId() const noexcept;
    void SetActiveEngineId(EngineId engineId);

    [[nodiscard]] EngineState GetEngineState(EngineId engineId) const noexcept;
    void SetEngineState(EngineId engineId, EngineState state);

    [[nodiscard]] bool IsSwitching() const noexcept;
    bool BeginSwitch() noexcept;
    void EndSwitch() noexcept;

    [[nodiscard]] const Status& GetLastStatus() const noexcept;
    void SetLastStatus(Status status);

    void SetActiveEngineChangedCallback(ActiveEngineChangedCallback callback);

    void Reset() noexcept;

private:
    ControllerState controllerState_ = ControllerState::Uninitialized;
    EngineId activeEngineId_ = EngineId::None;
    std::unordered_map<EngineId, EngineState> engineStates_;
    bool isSwitching_ = false;
    Status lastStatus_ = Status::Ok();
    ActiveEngineChangedCallback onActiveEngineChanged_;
};

}  // namespace probhat_feri
