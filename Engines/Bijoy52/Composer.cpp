#include "Composer.h"

namespace probhat_feri::bijoy {

namespace {

constexpr char16_t kCarA = u'\u09BE';          // া
constexpr char16_t kCarE = u'\u09C7';          // ে
constexpr char16_t kCarO = u'\u09CB';          // ো
constexpr char16_t kCarOU = u'\u09CC';         // ৌ
constexpr char16_t kAuMark = u'\u09D7';        // ৗ
constexpr char16_t kVowelA = u'\u0985';        // অ
constexpr char16_t kVowelAA = u'\u0986';       // আ
constexpr char16_t kConsonantYA = u'\u09AF';   // য
constexpr char16_t kConsonantRA = u'\u09B0';   // র
constexpr char16_t kHasanta = KeyMapping::kHasanta;  // ্
constexpr char16_t kZwj = KeyMapping::kZwj;          // U+200D
constexpr char16_t kNukta = KeyMapping::kNukta;      // U+09BC

[[nodiscard]] bool IsBengaliCodePoint(std::uint32_t cp) noexcept {
    return cp >= 0x0980u && cp <= 0x09FFu;
}

[[nodiscard]] bool StartsWithConsonant(std::u16string_view text) noexcept {
    return !text.empty() && KeyMapping::IsConsonantChar(text[0]);
}

[[nodiscard]] bool IsConsonantEndingAt(std::u16string_view text, std::size_t exclusiveEnd) noexcept {
    if (exclusiveEnd == 0 || exclusiveEnd > text.size()) {
        return false;
    }
    const char16_t last = text[exclusiveEnd - 1];
    if (KeyMapping::IsConsonantChar(last)) {
        return true;
    }
    if (last == kNukta && exclusiveEnd >= 2) {
        return KeyMapping::IsConsonantChar(text[exclusiveEnd - 2]);
    }
    return false;
}

}  // namespace

Composer::Composer(const BijoyConfig& config) : config_(config) {}

bool Composer::IsConsonantWithOptionalNuktaBefore(std::u16string_view text,
                                                  std::size_t exclusiveEnd,
                                                  std::size_t& outStart) noexcept {
    if (exclusiveEnd == 0 || exclusiveEnd > text.size()) {
        return false;
    }
    const char16_t last = text[exclusiveEnd - 1];
    if (KeyMapping::IsConsonantChar(last)) {
        outStart = exclusiveEnd - 1;
        return true;
    }
    if (last == kNukta && exclusiveEnd >= 2 && KeyMapping::IsConsonantChar(text[exclusiveEnd - 2])) {
        outStart = exclusiveEnd - 2;
        return true;
    }
    return false;
}

std::size_t Composer::FindPrecedingClusterStart(std::u16string_view text,
                                                std::size_t exclusiveEnd) noexcept {
    std::size_t pos = exclusiveEnd;

    // Skip trailing combining marks (vowel signs, nukta, chandrabindu, etc.) so
    // Reph lands on the consonant cluster carrying the syllable.
    while (pos > 0 && KeyMapping::IsCombiningMark(text[pos - 1]) && text[pos - 1] != kHasanta) {
        --pos;
    }

    std::size_t consStart = 0;
    if (!IsConsonantWithOptionalNuktaBefore(text, pos, consStart)) {
        return text.size() + 1u;  // Sentinel indicating no preceding consonant cluster
    }

    // Walk backward across conjunct links: C (্ C)*
    pos = consStart;
    while (pos >= 2 && text[pos - 1] == kHasanta) {
        std::size_t prevConsStart = 0;
        if (!IsConsonantWithOptionalNuktaBefore(text, pos - 1, prevConsStart)) {
            break;
        }
        // Stop before an existing reph (র + ্) so we don't nest two rephs before it.
        if (prevConsStart == pos - 2 && text[prevConsStart] == kConsonantRA &&
            (prevConsStart == 0 || text[prevConsStart - 1] != kHasanta)) {
            break;
        }
        pos = prevConsStart;
    }

    return pos;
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

void Composer::ApplyKey(std::u16string& buffer, const BijoyResolvedKey& key) {
    switch (key.action) {
        case BijoyKeyAction::LinkKey:
            ApplyLinkKey(buffer);
            break;
        case BijoyKeyAction::Reph:
            linkPending_ = false;
            ApplyReph(buffer);
            break;
        case BijoyKeyAction::RaPhala:
            linkPending_ = false;
            ApplyPhala(buffer, kConsonantRA, false);
            break;
        case BijoyKeyAction::YaPhala:
            linkPending_ = false;
            ApplyPhala(buffer, kConsonantYA, config_.enableRaYaPhalaZwj);
            break;
        case BijoyKeyAction::Text:
        default:
            ApplyText(buffer, key.text, key.usedLinkLayer);
            break;
    }
}

void Composer::ApplyLinkKey(std::u16string& buffer) {
    // Keep pre-kar (ি, ে, ৈ) visually parked at the end while the next consonant joins
    // the conjunct (e.g. d + j + g + Shift+N -> ক্ি + ষ -> ক্ষি).
    if (config_.enablePreKarReordering && !buffer.empty() && KeyMapping::IsPreKar(buffer.back())) {
        const std::size_t idxBeforeKar = buffer.size() - 1;
        if (IsConsonantEndingAt(buffer, idxBeforeKar)) {
            const char16_t preKar = buffer.back();
            buffer.back() = kHasanta;
            buffer.push_back(preKar);
            linkPending_ = true;
            return;
        }
    }

    buffer.push_back(kHasanta);
    linkPending_ = true;
}

void Composer::ApplyReph(std::u16string& buffer) {
    if (!config_.enableRephPostReorder || buffer.empty()) {
        buffer.push_back(kConsonantRA);
        buffer.push_back(kHasanta);
        return;
    }

    const std::size_t clusterStart = FindPrecedingClusterStart(buffer, buffer.size());
    if (clusterStart <= buffer.size()) {
        // Insert র + ্ immediately before the preceding consonant/conjunct cluster.
        const char16_t reph[] = {kConsonantRA, kHasanta};
        buffer.insert(clusterStart, reph, 2);
        return;
    }

    // No preceding consonant cluster: append র + ্ so input is never lost.
    buffer.push_back(kConsonantRA);
    buffer.push_back(kHasanta);
}

void Composer::ApplyPhala(std::u16string& buffer, char16_t phalaConsonant, bool allowZwjForRaYa) {
    // If buffer ends with pre-kar after a consonant (e.g. কি / কে), insert phala before pre-kar.
    char16_t trailingPreKar = 0;
    if (config_.enablePreKarReordering && buffer.size() >= 2 &&
        KeyMapping::IsPreKar(buffer.back()) && IsConsonantEndingAt(buffer, buffer.size() - 1)) {
        trailingPreKar = buffer.back();
        buffer.pop_back();
    }

    // For র + য-ফলা (v + Shift+Z), emit ZWJ so Unicode renders র‍্য instead of Reph (র্য).
    const bool isStandaloneRa =
        !buffer.empty() && buffer.back() == kConsonantRA &&
        (buffer.size() < 2 || buffer[buffer.size() - 2] != kHasanta);

    if (allowZwjForRaYa && phalaConsonant == kConsonantYA && isStandaloneRa) {
        buffer.push_back(kZwj);
    }

    buffer.push_back(kHasanta);
    buffer.push_back(phalaConsonant);

    if (trailingPreKar != 0) {
        buffer.push_back(trailingPreKar);
    }
}

void Composer::ApplyText(std::u16string& buffer, std::u16string_view text, bool usedLinkLayer) {
    if (text.empty()) {
        linkPending_ = false;
        return;
    }

    const bool wasLinkPending = linkPending_;
    linkPending_ = false;

    // 1. Link-layer resolution (g + kar -> independent vowel, g + Shift+G -> ॥, g + Shift+V -> ল-ফলা, etc.)
    if (wasLinkPending && usedLinkLayer) {
        if (buffer.size() >= 2 && KeyMapping::IsPreKar(buffer.back()) &&
            buffer[buffer.size() - 2] == kHasanta) {
            const char16_t preKar = buffer.back();
            buffer.erase(buffer.size() - 2, 2);
            if (!text.empty() && text[0] == kHasanta) {
                // ল-ফলা after pre-kar (e.g. d + j + g + Shift+V -> ক্লি)
                buffer.append(text);
                buffer.push_back(preKar);
            } else {
                // Independent vowel after pre-kar + link key
                buffer.push_back(preKar);
                buffer.append(text);
            }
            return;
        }
        if (!buffer.empty() && buffer.back() == kHasanta) {
            buffer.pop_back();
            buffer.append(text);
            return;
        }
    }

    if (!buffer.empty()) {
        const char16_t lastChar = buffer.back();

        // 2. অ + া -> আ
        if (lastChar == kVowelA && text.size() == 1 && text[0] == kCarA) {
            buffer.back() = kVowelAA;
            return;
        }

        // 3. Composite kar merging: ে + া -> ো (U+09CB), ে + ৗ -> ৌ (U+09CC).
        if (config_.enableCompositeKarMerge && lastChar == kCarE && text.size() == 1) {
            if (text[0] == kCarA) {
                buffer.back() = kCarO;
                return;
            }
            if (text[0] == kAuMark) {
                buffer.back() = kCarOU;
                return;
            }
        }

        // 4. Bijoy pre-kar (ি, ে, ৈ) reordering before consonant or conjunct.
        if (config_.enablePreKarReordering && KeyMapping::IsPreKar(lastChar) &&
            StartsWithConsonant(text)) {
            const std::size_t idxBeforeKar = buffer.size() - 1;
            const bool precededByHasanta = (idxBeforeKar >= 1 && buffer[idxBeforeKar - 1] == kHasanta);
            const bool precededByConsonant = IsConsonantEndingAt(buffer, idxBeforeKar);
            if (!precededByConsonant || precededByHasanta) {
                buffer.pop_back();
                buffer.append(text);
                buffer.push_back(lastChar);
                return;
            }
        }
    }

    buffer.append(text);
}

std::size_t Composer::BackspaceDeleteLength(std::u16string_view text) const noexcept {
    if (text.empty()) {
        return 0;
    }

    const std::size_t len = text.size();
    std::uint32_t lastCp = 0;
    std::size_t lastCount = 0;
    if (!DecodeCodePointBefore(text, len, lastCp, lastCount)) {
        return 0;
    }

    if (len > lastCount) {
        const std::size_t prevIdx = len - lastCount;
        std::uint32_t prevCp = 0;
        std::size_t prevCount = 0;
        if (!DecodeCodePointBefore(text, prevIdx, prevCp, prevCount)) {
            return lastCount;
        }

        const auto hasantaCp = static_cast<std::uint32_t>(kHasanta);
        const auto zwjCp = static_cast<std::uint32_t>(kZwj);

        // র + ZWJ + ্ + য -> remove ZWJ + ্ + য (3 units)
        if (prevCp == hasantaCp && lastCp != hasantaCp) {
            const std::size_t beforeHasantaIdx = prevIdx - prevCount;
            if (beforeHasantaIdx > 0) {
                std::uint32_t beforeHasantaCp = 0;
                std::size_t beforeHasantaCount = 0;
                if (DecodeCodePointBefore(text, beforeHasantaIdx, beforeHasantaCp, beforeHasantaCount) &&
                    beforeHasantaCp == zwjCp) {
                    return lastCount + prevCount + beforeHasantaCount;
                }
            }
            return lastCount + prevCount;
        }

        // Cursor right after "র + ZWJ + ্" -> remove "ZWJ + ্" (2 units) leaving "র".
        if (lastCp == hasantaCp && prevCp == zwjCp) {
            return lastCount + prevCount;
        }

        // Orphan ZWJ after Bengali character
        if (lastCp == zwjCp && IsBengaliCodePoint(prevCp)) {
            return lastCount + prevCount;
        }
    }

    return lastCount;
}

void Composer::ApplyBackspace(std::u16string& buffer) {
    const std::size_t deleteLen = BackspaceDeleteLength(buffer);
    if (deleteLen == 0 || deleteLen > buffer.size()) {
        return;
    }
    buffer.erase(buffer.size() - deleteLen);

    // Keep linkPending_ honest after deletion.
    if (buffer.empty()) {
        linkPending_ = false;
    } else if (buffer.back() == kHasanta) {
        linkPending_ = true;
    } else if (buffer.size() >= 2 && KeyMapping::IsPreKar(buffer.back()) &&
               buffer[buffer.size() - 2] == kHasanta) {
        linkPending_ = true;
    } else {
        linkPending_ = false;
    }
}

}  // namespace probhat_feri::bijoy
