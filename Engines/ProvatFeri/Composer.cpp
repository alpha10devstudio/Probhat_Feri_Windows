#include "Composer.h"

#include "KeyMapping.h"

#include <cstdint>

namespace probhat_feri::provat {

namespace {

constexpr char16_t kCarA = u'\u09BE';     // া
constexpr char16_t kCarI = u'\u09BF';     // ি
constexpr char16_t kCarII = u'\u09C0';    // ী
constexpr char16_t kCarU = u'\u09C1';     // ু
constexpr char16_t kCarUU = u'\u09C2';    // ূ
constexpr char16_t kCarR = u'\u09C3';     // ৃ
constexpr char16_t kCarE = u'\u09C7';     // ে
constexpr char16_t kCarOI = u'\u09C8';    // ৈ
constexpr char16_t kCarO = u'\u09CB';     // ো
constexpr char16_t kCarOU = u'\u09CC';    // ৌ
constexpr char16_t kAuMark = u'\u09D7';   // ৗ
constexpr char16_t kVowelA = u'\u0985';   // অ
constexpr char16_t kVowelAA = u'\u0986';  // আ
constexpr char16_t kVowelO = u'\u0993';   // ও
constexpr char16_t kConsonantYA = u'\u09AF';  // য
constexpr char16_t kConsonantRA = u'\u09B0';  // র
constexpr char16_t kHasanta = KeyMapping::kHasanta;  // ্
constexpr char16_t kZwj = KeyMapping::kZwj;          // U+200D
constexpr char16_t kNukta = KeyMapping::kNukta;      // U+09BC

[[nodiscard]] bool IsBengaliCodePoint(std::uint32_t cp) noexcept {
    return cp >= 0x0980u && cp <= 0x09FFu;
}

}  // namespace

Composer::Composer(const ProvatConfig& config) : config_(config) {}

bool Composer::IsPreKar(char16_t ch) noexcept {
    return ch == kCarI || ch == kCarE || ch == kCarOI;
}

bool Composer::EndsWithConsonant(std::u16string_view text, std::size_t exclusiveEnd) noexcept {
    if (exclusiveEnd == 0 || exclusiveEnd > text.size()) {
        return false;
    }
    const char16_t ch = text[exclusiveEnd - 1];
    if (KeyMapping::IsConsonantChar(ch)) {
        return true;
    }
    if (ch == kNukta && exclusiveEnd >= 2) {
        return KeyMapping::IsConsonantChar(text[exclusiveEnd - 2]);
    }
    return false;
}

bool Composer::StartsWithConsonant(std::u16string_view text) noexcept {
    return !text.empty() && KeyMapping::IsConsonantChar(text[0]);
}

bool Composer::DecodeCodePointBefore(std::u16string_view text,
                                     std::size_t exclusiveEnd,
                                     std::uint32_t& outCodePoint,
                                     std::size_t& outUnitCount) noexcept {
    if (exclusiveEnd == 0 || exclusiveEnd > text.size()) {
        return false;
    }

    const char16_t last = text[exclusiveEnd - 1];
    if (exclusiveEnd >= 2 && last >= 0xDC00u && last <= 0xDFFFu) {
        const char16_t high = text[exclusiveEnd - 2];
        if (high >= 0xD800u && high <= 0xDBFFu) {
            outCodePoint =
                0x10000u +
                ((static_cast<std::uint32_t>(high) - 0xD800u) << 10) +
                (static_cast<std::uint32_t>(last) - 0xDC00u);
            outUnitCount = 2;
            return true;
        }
    }

    outCodePoint = static_cast<std::uint32_t>(last);
    outUnitCount = 1;
    return true;
}

std::optional<std::u16string_view> Composer::ComposeIndependentVowel(
    std::u16string_view kar) const noexcept {
    if (kar.size() != 1) {
        return std::nullopt;
    }
    switch (kar[0]) {
        case kCarA:
            return u"\u0986";  // আ
        case kCarI:
            return u"\u0987";  // ই
        case kCarII:
            return u"\u0988";  // ঈ
        case kCarU:
            return u"\u0989";  // উ
        case kCarUU:
            return u"\u098A";  // ঊ
        case kCarR:
            return u"\u098B";  // ঋ
        case kCarE:
            return u"\u098F";  // এ
        case kCarOI:
            return u"\u0990";  // ঐ
        case kCarO:
        case kVowelO:
            return u"\u0993";  // ও
        case kCarOU:
        case kAuMark:
            return u"\u0994";  // ঔ
        default:
            return std::nullopt;
    }
}

ComposeResult Composer::ComposeBengaliInput(std::u16string_view beforeText,
                                            std::u16string_view newInput) const {
    if (beforeText.empty() || newInput.empty()) {
        return ComposeResult{0, std::u16string(newInput)};
    }

    const char16_t lastChar = beforeText.back();
    const auto independentVowel = ComposeIndependentVowel(newInput);
    const bool newIsSingleHasanta = (newInput.size() == 1 && newInput[0] == kHasanta);

    // 0. Restore reordered pre-kar (ি, ে, ৈ) after link key (্) when composing an
    //    independent vowel (e.g. ক + ি + ্ + ো -> "ক্ি" + "ো" -> "কিও").
    if (beforeText.size() >= 2 && independentVowel.has_value()) {
        const char16_t preKar = beforeText.back();
        const bool prevHasanta = (beforeText[beforeText.size() - 2] == kHasanta);
        if (IsPreKar(preKar) && prevHasanta) {
            std::u16string text;
            text.push_back(preKar);
            text.append(*independentVowel);
            return ComposeResult{2, std::move(text)};
        }
    }

    // 1. Double-hasanta (র + ্ + ্) inserts র-য ফলা ("র‍্য" = র + ZWJ + ্ + য),
    //    keeping single র + ্ + য as standard Reph ("র্য").
    if (config_.enableDoubleHasantaRaYa && newIsSingleHasanta && beforeText.size() >= 2 &&
        beforeText[beforeText.size() - 2] == kConsonantRA &&
        beforeText[beforeText.size() - 1] == kHasanta) {
        std::u16string text;
        text.push_back(kZwj);
        text.push_back(kHasanta);
        text.push_back(kConsonantYA);
        return ComposeResult{1, std::move(text)};
    }

    // 2. Link key (্) + kar -> independent vowel (আ..ঔ).
    if (lastChar == kHasanta && independentVowel.has_value()) {
        return ComposeResult{1, std::u16string(*independentVowel)};
    }

    // 3. অ + া -> আ
    if (lastChar == kVowelA && newInput.size() == 1 && newInput[0] == kCarA) {
        return ComposeResult{1, std::u16string(1, kVowelAA)};
    }

    // 4. Legacy composite kars: ে + া -> ো (U+09CB), ে + ৗ -> ৌ (U+09CC).
    if (lastChar == kCarE && newInput.size() == 1 && newInput[0] == kCarA) {
        return ComposeResult{1, std::u16string(1, kCarO)};
    }
    if (lastChar == kCarE && newInput.size() == 1 && newInput[0] == kAuMark) {
        return ComposeResult{1, std::u16string(1, kCarOU)};
    }

    // 5. Pre-kar (ি, ে, ৈ) reordering before consonant or conjunct.
    if (config_.enablePreKarReordering && IsPreKar(lastChar)) {
        const std::size_t idxBeforeKar = beforeText.size() - 1;
        const bool preKarPrecededByHasanta =
            (idxBeforeKar >= 1 && beforeText[idxBeforeKar - 1] == kHasanta);
        const bool preKarPrecededByConsonant = EndsWithConsonant(beforeText, idxBeforeKar);

        if (newIsSingleHasanta) {
            if (config_.enableDoubleHasantaRaYa && beforeText.size() >= 3 &&
                beforeText[beforeText.size() - 3] == kConsonantRA &&
                beforeText[beforeText.size() - 2] == kHasanta) {
                std::u16string text;
                text.push_back(kZwj);
                text.push_back(kHasanta);
                text.push_back(kConsonantYA);
                text.push_back(lastChar);
                return ComposeResult{2, std::move(text)};
            }
            if (preKarPrecededByConsonant) {
                std::u16string text;
                text.push_back(kHasanta);
                text.push_back(lastChar);
                return ComposeResult{1, std::move(text)};
            }
        }

        if (StartsWithConsonant(newInput) &&
            (!preKarPrecededByConsonant || preKarPrecededByHasanta)) {
            std::u16string text(newInput);
            text.push_back(lastChar);
            return ComposeResult{1, std::move(text)};
        }
    }

    return ComposeResult{0, std::u16string(newInput)};
}

std::size_t Composer::BackspaceDeleteLength(std::u16string_view textBeforeCursor) const noexcept {
    if (textBeforeCursor.empty()) {
        return 0;
    }

    const std::size_t len = textBeforeCursor.size();
    std::uint32_t lastCodePoint = 0;
    std::size_t lastCharCount = 0;
    if (!DecodeCodePointBefore(textBeforeCursor, len, lastCodePoint, lastCharCount)) {
        return 0;
    }

    if (config_.enableHasantaAwareBackspace && len > lastCharCount) {
        const std::size_t prevIndex = len - lastCharCount;
        std::uint32_t prevCodePoint = 0;
        std::size_t prevCharCount = 0;
        if (!DecodeCodePointBefore(textBeforeCursor, prevIndex, prevCodePoint, prevCharCount)) {
            return lastCharCount;
        }

        const std::uint32_t hasantaCp = static_cast<std::uint32_t>(kHasanta);
        const std::uint32_t zwjCp = static_cast<std::uint32_t>(kZwj);

        // "র + ZWJ + ্ + য" -> remove "ZWJ + ্ + য" (3 units) leaving "র".
        if (prevCodePoint == hasantaCp && lastCodePoint != hasantaCp) {
            const std::size_t beforeHasantaIndex = prevIndex - prevCharCount;
            if (beforeHasantaIndex > 0) {
                std::uint32_t beforeHasantaCp = 0;
                std::size_t beforeHasantaCount = 0;
                if (DecodeCodePointBefore(
                        textBeforeCursor, beforeHasantaIndex, beforeHasantaCp, beforeHasantaCount) &&
                    beforeHasantaCp == zwjCp) {
                    return lastCharCount + prevCharCount + beforeHasantaCount;
                }
            }
            return lastCharCount + prevCharCount;
        }

        // Cursor right after "র + ZWJ + ্" -> remove "ZWJ + ্" (2 units) leaving "র".
        if (lastCodePoint == hasantaCp && prevCodePoint == zwjCp) {
            return lastCharCount + prevCharCount;
        }

        // Legacy order "র + ্ + ZWJ + য" -> remove "্ + ZWJ + য" (3 units).
        if (prevCodePoint == zwjCp && lastCodePoint != hasantaCp && lastCodePoint != zwjCp) {
            const std::size_t beforeZwjIndex = prevIndex - prevCharCount;
            if (beforeZwjIndex > 0) {
                std::uint32_t beforeZwjCp = 0;
                std::size_t beforeZwjCount = 0;
                if (DecodeCodePointBefore(
                        textBeforeCursor, beforeZwjIndex, beforeZwjCp, beforeZwjCount) &&
                    beforeZwjCp == hasantaCp) {
                    return lastCharCount + prevCharCount + beforeZwjCount;
                }
            }
        }

        // Never leave an orphan invisible ZWJ stuck behind a Bengali character.
        if (lastCodePoint == zwjCp && IsBengaliCodePoint(prevCodePoint)) {
            return lastCharCount + prevCharCount;
        }
    }

    return lastCharCount;
}

}  // namespace probhat_feri::provat
