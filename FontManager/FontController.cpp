#include "FontController.h"

#include <algorithm>
#include <cctype>
#include <string_view>

namespace probhat_feri::fonts {

namespace {

[[nodiscard]] std::string ToLowerCopy(std::string_view input) {
    std::string out(input);
    std::transform(out.begin(), out.end(), out.begin(), [](char ch) {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    });
    return out;
}

[[nodiscard]] bool ContainsIgnoreCase(std::string_view haystack, std::string_view needle) {
    return ToLowerCopy(haystack).find(ToLowerCopy(needle)) != std::string::npos;
}

[[nodiscard]] bool IsPreferredForEngine(const EngineFontPreference& pref,
                                          std::string_view familyName) {
    if (FontScanner::EqualsIgnoreCase(pref.defaultFontFamily, familyName)) {
        return true;
    }
    for (const auto& fallback : pref.fallbackFamilies) {
        if (FontScanner::EqualsIgnoreCase(fallback, familyName)) {
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool BelongsToEngineCollection(EngineId engineId,
                                             const EngineFontPreference& pref,
                                             const FontDescriptor& font) {
    if (IsPreferredForEngine(pref, font.familyName)) {
        return true;
    }

    switch (engineId) {
        case EngineId::Bijoy52:
            // Legacy Bijoy fonts belong solely to the Bijoy 52 collection.
            return ContainsIgnoreCase(font.familyName, "sutonny") ||
                   ContainsIgnoreCase(font.familyName, "mj");
        case EngineId::ProvatFeri:
            // Never leak legacy SutonnyMJ ANSI fonts into PROBHAT FERI Unicode choices.
            if (ContainsIgnoreCase(font.familyName, "sutonnymj")) {
                return false;
            }
            return ContainsIgnoreCase(font.familyName, "beng") ||
                   ContainsIgnoreCase(font.familyName, "bangla") ||
                   ContainsIgnoreCase(font.familyName, "nikosh") ||
                   ContainsIgnoreCase(font.familyName, "kalpurush") ||
                   ContainsIgnoreCase(font.familyName, "solaiman") ||
                   ContainsIgnoreCase(font.familyName, "siliguri") ||
                   ContainsIgnoreCase(font.scriptTag, "beng");
        case EngineId::English:
            if (ContainsIgnoreCase(font.familyName, "sutonny") ||
                ContainsIgnoreCase(font.familyName, "beng") ||
                ContainsIgnoreCase(font.familyName, "bangla") ||
                ContainsIgnoreCase(font.familyName, "nikosh")) {
                return false;
            }
            return ContainsIgnoreCase(font.scriptTag, "latn") ||
                   ContainsIgnoreCase(font.familyName, "inter") ||
                   ContainsIgnoreCase(font.familyName, "roboto") ||
                   ContainsIgnoreCase(font.familyName, "segoe") ||
                   ContainsIgnoreCase(font.familyName, "arial") ||
                   ContainsIgnoreCase(font.familyName, "calibri");
        case EngineId::None:
        default:
            return false;
    }
}

}  // namespace

Status FontController::ScanInstalledFonts() {
    return scanner_.ScanInstalledFonts();
}

Status FontController::RefreshFontList() {
    return scanner_.ScanInstalledFonts();
}

std::vector<FontDescriptor> FontController::GetAvailableFonts() const {
    return scanner_.GetScannedFonts();
}

std::vector<FontDescriptor> FontController::GetAvailableFontsForEngine(EngineId engineId) const {
    const EngineFontPreference pref = selector_.GetPreference(engineId);
    if (pref.engineId == EngineId::None) {
        return {};
    }

    std::vector<FontDescriptor> filtered;
    for (const auto& font : scanner_.GetScannedFonts()) {
        if (!BelongsToEngineCollection(engineId, pref, font)) {
            continue;
        }
        FontDescriptor copy = font;
        copy.isDefaultForEngine =
            FontScanner::EqualsIgnoreCase(pref.defaultFontFamily, font.familyName);
        filtered.push_back(std::move(copy));
    }
    return filtered;
}

EngineFontPreference FontController::GetPreference(EngineId engineId) const {
    return selector_.GetPreference(engineId);
}

Status FontController::SetSelectedFont(EngineId engineId, const std::string& familyName) {
    return selector_.SetSelectedFont(engineId, familyName);
}

Status FontController::RestoreDefaultFont(EngineId engineId) {
    return selector_.RestoreDefaultFont(engineId);
}

std::string FontController::ResolvePreviewFont(EngineId engineId) const {
    return FontFallback::ResolvePreviewFont(selector_.GetPreference(engineId), scanner_);
}

FontScanner& FontController::GetScanner() noexcept {
    return scanner_;
}

const FontScanner& FontController::GetScanner() const noexcept {
    return scanner_;
}

FontSelector& FontController::GetSelector() noexcept {
    return selector_;
}

const FontSelector& FontController::GetSelector() const noexcept {
    return selector_;
}

FontInstaller& FontController::GetInstaller() noexcept {
    return installer_;
}

const FontInstaller& FontController::GetInstaller() const noexcept {
    return installer_;
}

FontUninstaller& FontController::GetUninstaller() noexcept {
    return uninstaller_;
}

const FontUninstaller& FontController::GetUninstaller() const noexcept {
    return uninstaller_;
}

}  // namespace probhat_feri::fonts
