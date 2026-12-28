#pragma once

#include "CommonTypes.h"

#include <cstdint>
#include <string>

namespace probhat_feri::bijoy {

// Output encoding workflow for Engine 02 — BIJOY 52.
// Unicode mode works across Windows 10/11 apps (e.g. SutonnyOMJ, Noto Sans Bengali, Nikosh).
// ClassicAnsi mode requires a verified SutonnyMJ ANSI byte-mapping table loaded into
// EncodingConverter; unmapped characters are reported honestly rather than guessed.
enum class BijoyOutputMode : std::uint8_t {
    Unicode = 0,
    ClassicAnsi = 1
};

// Independent configuration for the BIJOY 52 input engine.
// Must never share settings or state with PROBHAT FERI or ENGLISH.
struct BijoyConfig {
    BijoyOutputMode outputMode = BijoyOutputMode::Unicode;
    bool useBengaliDigits = true;
    bool enablePreKarReordering = true;
    bool enableRephPostReorder = true;
    bool enableCompositeKarMerge = true;     // ে + া -> ো, ে + ৗ -> ৌ
    bool enableLinkKeyVowels = true;         // g + kar -> independent vowel (আ..ঔ)
    bool enableRaYaPhalaZwj = true;          // র + য-ফলা (v + Shift+Z) -> র + ZWJ + ্ + য
    std::string defaultFontFamily = "SutonnyMJ";
    std::string unicodeFallbackFont = "SutonnyOMJ";

    [[nodiscard]] static BijoyConfig CreateDefault();
    [[nodiscard]] bool Validate() const noexcept;
};

}  // namespace probhat_feri::bijoy
