#include "FontSettings.h"

namespace probhat_feri::settings {

namespace {
const std::string kEmptyFont;
}

FontSettings FontSettings::CreateDefault() {
    return FontSettings{};
}

const std::string& FontSettings::GetFontForEngine(EngineId id) const noexcept {
    switch (id) {
        case EngineId::ProvatFeri:
            return provatFeriFont;
        case EngineId::Bijoy52:
            return bijoy52Font;
        case EngineId::English:
            return englishFont;
        case EngineId::None:
        default:
            return kEmptyFont;
    }
}

Status FontSettings::SetFontForEngine(EngineId id, const std::string& familyName) {
    if (familyName.empty()) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Font family name must not be empty.");
    }
    switch (id) {
        case EngineId::ProvatFeri:
            provatFeriFont = familyName;
            return Status::Ok();
        case EngineId::Bijoy52:
            bijoy52Font = familyName;
            return Status::Ok();
        case EngineId::English:
            englishFont = familyName;
            return Status::Ok();
        case EngineId::None:
        default:
            return Status::MakeError(
                StatusCode::InvalidArgument, "Invalid engine id for font setting.");
    }
}

Status FontSettings::RestoreDefaultForEngine(EngineId id) {
    switch (id) {
        case EngineId::ProvatFeri:
            provatFeriFont = kDefaultProvatFeriFont;
            return Status::Ok();
        case EngineId::Bijoy52:
            bijoy52Font = kDefaultBijoy52Font;
            return Status::Ok();
        case EngineId::English:
            englishFont = kDefaultEnglishFont;
            return Status::Ok();
        case EngineId::None:
        default:
            return Status::MakeError(
                StatusCode::InvalidArgument, "Invalid engine id for font restore.");
    }
}

Status FontSettings::Validate() const {
    if (provatFeriFont.empty() || bijoy52Font.empty() || englishFont.empty()) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "All three engines must have a non-empty font family name.");
    }
    return Status::Ok();
}

Status FontSettings::ApplyToFontManager(fonts::FontController& fontManager) const {
    Status status = Validate();
    if (!status.IsOk()) {
        return status;
    }
    status = fontManager.SetSelectedFont(EngineId::ProvatFeri, provatFeriFont);
    if (!status.IsOk()) {
        return status;
    }
    status = fontManager.SetSelectedFont(EngineId::Bijoy52, bijoy52Font);
    if (!status.IsOk()) {
        return status;
    }
    return fontManager.SetSelectedFont(EngineId::English, englishFont);
}

void FontSettings::CaptureFromFontManager(const fonts::FontController& fontManager) {
    const auto p = fontManager.GetPreference(EngineId::ProvatFeri);
    const auto b = fontManager.GetPreference(EngineId::Bijoy52);
    const auto e = fontManager.GetPreference(EngineId::English);
    if (!p.selectedFontFamily.empty()) {
        provatFeriFont = p.selectedFontFamily;
    }
    if (!b.selectedFontFamily.empty()) {
        bijoy52Font = b.selectedFontFamily;
    }
    if (!e.selectedFontFamily.empty()) {
        englishFont = e.selectedFontFamily;
    }
}

}  // namespace probhat_feri::settings
