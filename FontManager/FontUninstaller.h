#pragma once

#include "CommonTypes.h"
#include "FontInstaller.h"

#include <string>
#include <string_view>

namespace probhat_feri::fonts {

// Safely unregisters ONLY fonts explicitly installed and tracked by FontInstaller.
// Never removes Windows system fonts or pre-existing user-installed fonts.
class FontUninstaller {
public:
    FontUninstaller() = default;

    [[nodiscard]] static bool CanUninstallFont(
        std::string_view familyName,
        const FontInstaller& installer) noexcept;

    Status UninstallFont(const std::string& familyName, FontInstaller& installer);
};

}  // namespace probhat_feri::fonts
