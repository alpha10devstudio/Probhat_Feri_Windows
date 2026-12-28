#include "GeneralSettings.h"

namespace probhat_feri::settings {

GeneralSettings GeneralSettings::CreateDefault() {
    return GeneralSettings{};
}

Status GeneralSettings::Validate() const {
    if (uiLanguage != "bn-BD" && uiLanguage != "en-US") {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "UI language must be either 'bn-BD' or 'en-US'.");
    }
    return Status::Ok();
}

}  // namespace probhat_feri::settings
