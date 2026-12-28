#include "EngineManager.h"

#include <utility>

namespace probhat_feri {

Status EngineManager::RegisterEngine(std::unique_ptr<IEngine> engine) {
    if (!engine) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Cannot register a null engine instance.");
    }

    const EngineId id = engine->GetId();
    if (id == EngineId::None) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Cannot register an engine with EngineId::None.");
    }

    if (engines_.contains(id)) {
        return Status::MakeError(
            StatusCode::Conflict,
            "Engine is already registered: " + std::string(EngineIdToEnglishName(id)));
    }

    engines_.emplace(id, std::move(engine));
    return Status::Ok();
}

Status EngineManager::UnregisterEngine(EngineId engineId) {
    const auto it = engines_.find(engineId);
    if (it == engines_.end()) {
        return Status::MakeError(
            StatusCode::NotFound,
            "Engine is not registered: " + std::string(EngineIdToEnglishName(engineId)));
    }

    engines_.erase(it);
    return Status::Ok();
}

bool EngineManager::HasEngine(EngineId engineId) const noexcept {
    return engines_.contains(engineId);
}

std::size_t EngineManager::GetEngineCount() const noexcept {
    return engines_.size();
}

std::vector<EngineId> EngineManager::GetRegisteredEngineIds() const {
    std::vector<EngineId> ids;
    ids.reserve(engines_.size());
    for (const auto& [id, _] : engines_) {
        ids.push_back(id);
    }
    return ids;
}

IEngine* EngineManager::FindEngine(EngineId engineId) noexcept {
    const auto it = engines_.find(engineId);
    return (it != engines_.end()) ? it->second.get() : nullptr;
}

const IEngine* EngineManager::FindEngine(EngineId engineId) const noexcept {
    const auto it = engines_.find(engineId);
    return (it != engines_.end()) ? it->second.get() : nullptr;
}

Status EngineManager::InitializeAll() {
    for (const auto& [id, engine] : engines_) {
        if (engine->GetState() != EngineState::Uninitialized) {
            continue;
        }
        const Status status = engine->Initialize();
        if (!status.IsOk()) {
            return Status::MakeError(
                status.code,
                "Failed to initialize engine " + std::string(EngineIdToEnglishName(id)) +
                    (status.message.empty() ? "" : ": " + status.message));
        }
    }
    return Status::Ok();
}

void EngineManager::ResetAllEngines() {
    for (const auto& [_, engine] : engines_) {
        engine->ResetState();
    }
}

void EngineManager::Clear() noexcept {
    engines_.clear();
}

}  // namespace probhat_feri
