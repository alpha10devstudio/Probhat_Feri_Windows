#include "LayoutSettings.h"

namespace probhat_feri::settings {

LayoutSettings LayoutSettings::CreateDefault() {
    return LayoutSettings{};
}

bool LayoutSettings::IsEngineEnabled(EngineId id) const noexcept {
    switch (id) {
        case EngineId::ProvatFeri:
            return provatFeriEnabled;
        case EngineId::Bijoy52:
            return bijoy52Enabled;
        case EngineId::English:
            return englishEnabled;
        case EngineId::None:
        default:
            return false;
    }
}

Status LayoutSettings::Validate() const {
    if (!provatFeriEnabled && !bijoy52Enabled && !englishEnabled) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "At least one input engine must remain enabled.");
    }
    if (defaultActiveEngine != EngineId::ProvatFeri &&
        defaultActiveEngine != EngineId::Bijoy52 &&
        defaultActiveEngine != EngineId::English) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Default active engine must be PROBHAT FERI, BIJOY 52, or English.");
    }
    if (!IsEngineEnabled(defaultActiveEngine)) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Default active engine cannot be disabled.");
    }
    if (bijoyOutputMode != bijoy::BijoyOutputMode::Unicode &&
        bijoyOutputMode != bijoy::BijoyOutputMode::ClassicAnsi) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Invalid BIJOY 52 output mode.");
    }
    return Status::Ok();
}

}  // namespace probhat_feri::settings
