#include "FontFallback.h"

namespace probhat_feri::fonts {

std::string FontFallback::ResolvePreviewFont(const EngineFontPreference& preference,
                                             const FontScanner& scanner) {
    // Prefer the user's selected font when installed (or when no scan data exists yet).
    const bool hasScanData = !scanner.GetScannedFonts().empty();
    if (!preference.selectedFontFamily.empty() &&
        (!hasScanData || scanner.IsFontInstalled(preference.selectedFontFamily))) {
        return preference.selectedFontFamily;
    }

    // Next try the engine's approved default font.
    if (!preference.defaultFontFamily.empty() &&
        scanner.IsFontInstalled(preference.defaultFontFamily)) {
        return preference.defaultFontFamily;
    }

    // Walk engine-specific fallback candidates in priority order.
    for (const std::string& candidate : preference.fallbackFamilies) {
        if (!candidate.empty() && scanner.IsFontInstalled(candidate)) {
            return candidate;
        }
    }

    // Final honest fallback: return default font name so UI can display status.
    return !preference.defaultFontFamily.empty()
               ? preference.defaultFontFamily
               : preference.selectedFontFamily;
}

}  // namespace probhat_feri::fonts
