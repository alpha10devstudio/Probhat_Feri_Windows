#pragma once

#include "FontInterface.h"
#include "FontScanner.h"

#include <string>

namespace probhat_feri::fonts {

// Resolves the best available font family for an IME UI preview without
// modifying any engine preference or overriding target app document fonts.
class FontFallback {
public:
    [[nodiscard]] static std::string ResolvePreviewFont(
        const EngineFontPreference& preference,
        const FontScanner& scanner);
};

}  // namespace probhat_feri::fonts
