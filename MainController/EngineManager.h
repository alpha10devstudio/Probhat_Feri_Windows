#pragma once

#include "CommonTypes.h"
#include "EngineInterface.h"

#include <cstddef>
#include <map>
#include <memory>
#include <vector>

namespace probhat_feri {

// Owns and manages the independent input engine instances (PROBHAT FERI,
// BIJOY 52, ENGLISH). Engines are accessed strictly through IEngine.
class EngineManager {
public:
    EngineManager() = default;

    EngineManager(const EngineManager&) = delete;
    EngineManager& operator=(const EngineManager&) = delete;
    EngineManager(EngineManager&&) noexcept = default;
    EngineManager& operator=(EngineManager&&) noexcept = default;

    Status RegisterEngine(std::unique_ptr<IEngine> engine);
    Status UnregisterEngine(EngineId engineId);

    [[nodiscard]] bool HasEngine(EngineId engineId) const noexcept;
    [[nodiscard]] std::size_t GetEngineCount() const noexcept;
    [[nodiscard]] std::vector<EngineId> GetRegisteredEngineIds() const;

    [[nodiscard]] IEngine* FindEngine(EngineId engineId) noexcept;
    [[nodiscard]] const IEngine* FindEngine(EngineId engineId) const noexcept;

    Status InitializeAll();
    void ResetAllEngines();
    void Clear() noexcept;

private:
    std::map<EngineId, std::unique_ptr<IEngine>> engines_;
};

}  // namespace probhat_feri
