#pragma once

#include "CommonTypes.h"

#include <string>

namespace probhat_feri::provat {

// Independent configuration for the PROBHAT FERI Bengali Unicode engine.
struct ProvatConfig {
    bool useBengaliDigits = true;
    bool enableDoubleHasantaRaYa = true;
    bool enablePreKarReordering = true;
    bool enableHasantaAwareBackspace = true;
    std::string defaultFontFamily = "Noto Sans Bengali";

    [[nodiscard]] static ProvatConfig CreateDefault();
    [[nodiscard]] bool Validate() const noexcept;
};

}  // namespace probhat_feri::provat
