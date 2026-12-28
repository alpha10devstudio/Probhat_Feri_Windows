#pragma once

#include "BijoyConfig.h"
#include "CommonTypes.h"

namespace probhat_feri::settings {

// Layout-level preferences keeping all three input engines strictly separate.
struct LayoutSettings {
    EngineId defaultActiveEngine = EngineId::English;

    // Per-engine enable toggles (at least one engine must stay enabled).
    bool provatFeriEnabled = true;
    bool bijoy52Enabled = true;
    bool englishEnabled = true;

    // Engine 01 — PROBHAT FERI (independent Unicode settings).
    bool provatUseBengaliDigits = true;

    // Engine 02 — BIJOY 52 (independent Bijoy settings).
    bijoy::BijoyOutputMode bijoyOutputMode = bijoy::BijoyOutputMode::Unicode;
    bool bijoyUseBengaliDigits = true;

    // Engine 03 — ENGLISH (independent QWERTY settings).
    bool englishPassThroughMode = true;

    [[nodiscard]] static LayoutSettings CreateDefault();
    [[nodiscard]] bool IsEngineEnabled(EngineId id) const noexcept;
    [[nodiscard]] Status Validate() const;
    [[nodiscard]] bool operator==(const LayoutSettings& other) const noexcept = default;
};

}  // namespace probhat_feri::settings
