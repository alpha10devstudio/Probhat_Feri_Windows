#pragma once

#include "ProvatConfig.h"

#include <cstddef>
#include <optional>
#include <string>
#include <string_view>

namespace probhat_feri::provat {

struct ComposeResult {
    std::size_t deleteBefore = 0;
    std::u16string commitText;
};

// Direct C++20 port of Android app/src/main/java/com/alpha10/probhatferi/typing/UnicodeComposer.kt.
// Handles:
//  - Pre-kar + hasanta + kar -> pre-kar + independent vowel (e.g. ক+ি+্+ো -> কিও)
//  - Double-hasanta (র + ্ + ্) -> র‍্য (র + ZWJ + ্ + য) while single র + ্ + য stays Reph
//  - Independent vowels via link key (্ + kar -> আ..ঔ) and অ + া -> আ
//  - Legacy composite kars: ে + া -> ো (U+09CB), ে + ৗ -> ৌ (U+09CC)
//  - Pre-kar (ি, ে, ৈ) reordering before consonant or conjunct
//  - Surrogate-safe and hasanta/ZWJ-aware Backspace deletion
class Composer {
public:
    explicit Composer(const ProvatConfig& config = ProvatConfig::CreateDefault());

    [[nodiscard]] std::optional<std::u16string_view> ComposeIndependentVowel(
        std::u16string_view kar) const noexcept;

    [[nodiscard]] ComposeResult ComposeBengaliInput(
        std::u16string_view beforeText,
        std::u16string_view newInput) const;

    [[nodiscard]] std::size_t BackspaceDeleteLength(
        std::u16string_view textBeforeCursor) const noexcept;

private:
    static bool IsPreKar(char16_t ch) noexcept;
    static bool EndsWithConsonant(std::u16string_view text, std::size_t exclusiveEnd) noexcept;
    static bool StartsWithConsonant(std::u16string_view text) noexcept;
    static bool DecodeCodePointBefore(std::u16string_view text,
                                      std::size_t exclusiveEnd,
                                      std::uint32_t& outCodePoint,
                                      std::size_t& outUnitCount) noexcept;

    ProvatConfig config_;
};

}  // namespace probhat_feri::provat
