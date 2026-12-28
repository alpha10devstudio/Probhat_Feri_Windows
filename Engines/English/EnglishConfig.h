#pragma once

#include <string>

namespace probhat_feri::english {

// Independent configuration for Engine 03 — ENGLISH (standard QWERTY).
// Must remain completely decoupled from PROBHAT FERI and BIJOY 52.
struct EnglishConfig {
    // When true (default for native Windows), ProcessKey returns PassThrough so the
    // OS and target application handle standard keyboard input, dead keys, and
    // navigation identically to native Windows typing.
    // When false, printable standard US-QWERTY keys are explicitly emitted via
    // OutputEvent::Commit with exact Shift/CapsLock capitalization and punctuation.
    bool passThroughMode = true;
    bool respectCapsLock = true;
    std::string defaultFontFamily = "Inter";
    std::string secondaryFontFamily = "Roboto";

    [[nodiscard]] static EnglishConfig CreateDefault();
    [[nodiscard]] bool Validate() const noexcept;
};

}  // namespace probhat_feri::english
