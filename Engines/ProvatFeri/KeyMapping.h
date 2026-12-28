#pragma once

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace probhat_feri::provat {

// Ported directly from Android app/src/main/java/com/alpha10/probhatferi/layout/ProbhatBanglaLayout.kt
// and physical key mapping in ProbhatFeriImeService.kt.
// Keys marked verified = false reflect Android's ongoing review flags honestly.
struct BanglaKeyEntry {
    std::uint32_t virtualKey = 0;   // Windows VK_* code (ASCII uppercase 'A'..'Z')
    std::string_view keyCodeName;   // Android KeyEvent code name (e.g. "KeyQ")
    std::u16string_view baseText;
    std::u16string_view shiftText;
    bool verified = true;
    std::string_view note;
};

class KeyMapping {
public:
    static constexpr char16_t kHasanta = u'\u09CD';
    static constexpr char16_t kDanda = u'\u0964';
    static constexpr char16_t kZwj = u'\u200D';
    static constexpr char16_t kNukta = u'\u09BC';
    static constexpr char16_t kDottedCircle = u'\u25CC';

    [[nodiscard]] static const std::vector<BanglaKeyEntry>& GetAlphaMappings();
    [[nodiscard]] static const std::vector<std::u16string_view>& GetBengaliDigits();
    [[nodiscard]] static const std::vector<std::string_view>& GetUnverifiedItems();

    // Maps a physical Windows virtual key code ('A'..'Z' or unshifted '0'..'9')
    // to its PROBHAT FERI Bengali UTF-16 output string.
    [[nodiscard]] static std::optional<std::u16string_view> MapVirtualKey(
        std::uint32_t virtualKey,
        bool shifted,
        bool useBengaliDigits = true) noexcept;

    [[nodiscard]] static const BanglaKeyEntry* FindAlphaEntry(std::uint32_t virtualKey) noexcept;
    [[nodiscard]] static bool IsCombiningMark(char16_t ch) noexcept;
    [[nodiscard]] static bool IsConsonantChar(char16_t ch) noexcept;
};

}  // namespace probhat_feri::provat
