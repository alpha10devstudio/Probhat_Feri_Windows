#include "FontSelector.h"

namespace probhat_feri::fonts {

FontSelector::FontSelector() {
    preferences_.emplace(EngineId::ProvatFeri, CreateDefaultPreference(EngineId::ProvatFeri));
    preferences_.emplace(EngineId::Bijoy52, CreateDefaultPreference(EngineId::Bijoy52));
    preferences_.emplace(EngineId::English, CreateDefaultPreference(EngineId::English));
}

EngineFontPreference FontSelector::CreateDefaultPreference(EngineId engineId) {
    EngineFontPreference pref;
    pref.engineId = engineId;

    switch (engineId) {
        case EngineId::ProvatFeri:
            pref.defaultFontFamily = "Noto Sans Bengali";
            pref.selectedFontFamily = pref.defaultFontFamily;
            pref.fallbackFamilies = {"Nikosh", "Hind Siliguri", "Nirmala UI", "Vrinda"};
            pref.previewSampleUtf16 = u"প্রভাতফেরী — আমার সোনার বাংলা, আমি তোমায় ভালোবাসি।";
            break;
        case EngineId::Bijoy52:
            // Kept strictly separate from PROBHAT FERI Unicode font collection.
            pref.defaultFontFamily = "SutonnyMJ";
            pref.selectedFontFamily = pref.defaultFontFamily;
            pref.fallbackFamilies = {"SutonnyOMJ", "Nirmala UI"};
            pref.previewSampleUtf16 = u"বিজয় ৫২ — আমার সোনার বাংলা";
            break;
        case EngineId::English:
            pref.defaultFontFamily = "Inter";
            pref.selectedFontFamily = pref.defaultFontFamily;
            pref.fallbackFamilies = {"Roboto", "Segoe UI", "Arial"};
            pref.previewSampleUtf16 =
                u"PROBHAT FERI — The quick brown fox jumps over the lazy dog.";
            break;
        case EngineId::None:
        default:
            break;
    }

    return pref;
}

EngineFontPreference FontSelector::GetPreference(EngineId engineId) const {
    const auto it = preferences_.find(engineId);
    return (it != preferences_.end()) ? it->second : EngineFontPreference{};
}

std::vector<EngineFontPreference> FontSelector::GetAllPreferences() const {
    std::vector<EngineFontPreference> out;
    out.reserve(preferences_.size());
    for (const auto& [_, pref] : preferences_) {
        out.push_back(pref);
    }
    return out;
}

Status FontSelector::SetSelectedFont(EngineId engineId, const std::string& familyName) {
    auto it = preferences_.find(engineId);
    if (it == preferences_.end()) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Cannot set font for unknown or EngineId::None engine.");
    }
    if (familyName.empty()) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Font family name must not be empty.");
    }

    it->second.selectedFontFamily = familyName;
    return Status::Ok();
}

Status FontSelector::RestoreDefaultFont(EngineId engineId) {
    auto it = preferences_.find(engineId);
    if (it == preferences_.end()) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Cannot restore default font for unknown or EngineId::None engine.");
    }

    it->second.selectedFontFamily = it->second.defaultFontFamily;
    return Status::Ok();
}

}  // namespace probhat_feri::fonts
