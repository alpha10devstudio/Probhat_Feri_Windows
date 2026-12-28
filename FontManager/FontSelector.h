#pragma once

#include "CommonTypes.h"
#include "FontInterface.h"

#include <map>
#include <string>
#include <vector>

namespace probhat_feri::fonts {

// Maintains completely independent per-engine font selections and defaults.
// Updating one engine's font never modifies another engine's configuration.
class FontSelector {
public:
    FontSelector();

    [[nodiscard]] EngineFontPreference GetPreference(EngineId engineId) const;
    [[nodiscard]] std::vector<EngineFontPreference> GetAllPreferences() const;

    Status SetSelectedFont(EngineId engineId, const std::string& familyName);
    Status RestoreDefaultFont(EngineId engineId);

    [[nodiscard]] static EngineFontPreference CreateDefaultPreference(EngineId engineId);

private:
    std::map<EngineId, EngineFontPreference> preferences_;
};

}  // namespace probhat_feri::fonts
