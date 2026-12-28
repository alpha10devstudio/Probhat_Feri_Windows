#include "EncodingConverter.h"

#include "KeyMapping.h"

#include <algorithm>

namespace probhat_feri::bijoy {

namespace {

constexpr char16_t kHasanta = KeyMapping::kHasanta;  // ্
constexpr char16_t kNukta = KeyMapping::kNukta;      // U+09BC
constexpr char16_t kCarE = u'\u09C7';                // ে
constexpr char16_t kCarA = u'\u09BE';                // া
constexpr char16_t kCarO = u'\u09CB';                // ো
constexpr char16_t kCarOU = u'\u09CC';               // ৌ
constexpr char16_t kAuMark = u'\u09D7';              // ৗ

[[nodiscard]] std::size_t ConsumeConsonantCluster(std::u16string_view text, std::size_t start) noexcept {
    std::size_t pos = start;
    if (pos >= text.size() || !KeyMapping::IsConsonantChar(text[pos])) {
        return start;
    }
    ++pos;
    if (pos < text.size() && text[pos] == kNukta) {
        ++pos;
    }
    while (pos + 1 < text.size() && text[pos] == kHasanta && KeyMapping::IsConsonantChar(text[pos + 1])) {
        pos += 2;
        if (pos < text.size() && text[pos] == kNukta) {
            ++pos;
        }
    }
    return pos;
}

}  // namespace

EncodingConverter::EncodingConverter() = default;

EncodingType EncodingConverter::GetSourceEncoding() const noexcept {
    return EncodingType::BijoyLegacyAnsi;
}

EncodingType EncodingConverter::GetTargetEncoding() const noexcept {
    return EncodingType::UnicodeUtf16;
}

bool EncodingConverter::IsWhitespaceByte(std::uint8_t byte) noexcept {
    return byte == 0x09u || byte == 0x0Au || byte == 0x0Du || byte == 0x20u;
}

bool EncodingConverter::IsWhitespaceChar(char16_t ch) noexcept {
    return ch == u'\t' || ch == u'\n' || ch == u'\r' || ch == u' ';
}

Status EncodingConverter::LoadMappingTable(std::vector<LegacyEncodingEntry> entries) {
    if (entries.empty()) {
        return Status::MakeError(StatusCode::InvalidArgument,
                                 "Legacy mapping table must not be empty");
    }

    for (const auto& entry : entries) {
        if (entry.legacyBytes.empty() || entry.unicodeText.empty()) {
            return Status::MakeError(StatusCode::InvalidArgument,
                                     "Legacy mapping entries must have non-empty bytes and unicodeText");
        }
    }

    // Sort longest legacy sequence first for greedy deterministic matching.
    std::sort(entries.begin(), entries.end(),
              [](const LegacyEncodingEntry& a, const LegacyEncodingEntry& b) {
                  if (a.legacyBytes.size() != b.legacyBytes.size()) {
                      return a.legacyBytes.size() > b.legacyBytes.size();
                  }
                  return a.legacyBytes < b.legacyBytes;
              });

    entries_ = std::move(entries);
    hasVerifiedTable_ = true;
    return Status::Ok();
}

void EncodingConverter::ClearCustomTable() noexcept {
    entries_.clear();
    hasVerifiedTable_ = false;
}

bool EncodingConverter::HasVerifiedLegacyTable() const noexcept {
    return hasVerifiedTable_;
}

std::size_t EncodingConverter::GetTableEntryCount() const noexcept {
    return entries_.size();
}

EncodingConversionResult EncodingConverter::ConvertToUnicode(
    const std::vector<std::uint8_t>& legacyInput) const {
    EncodingConversionResult result;
    if (legacyInput.empty()) {
        return result;
    }

    bool allWhitespace = true;
    for (std::uint8_t b : legacyInput) {
        if (!IsWhitespaceByte(b)) {
            allWhitespace = false;
            break;
        }
    }
    if (allWhitespace) {
        result.unicodeText.reserve(legacyInput.size());
        for (std::uint8_t b : legacyInput) {
            result.unicodeText.push_back(static_cast<char16_t>(b));
        }
        return result;
    }

    if (!hasVerifiedTable_) {
        result.status = Status::MakeError(
            StatusCode::Unsupported,
            "No verified SutonnyMJ legacy ANSI mapping table loaded. Load a verified table before converting legacy Bijoy bytes.");
        result.unmappedCount = legacyInput.size();
        return result;
    }

    std::u16string visual;
    std::size_t pos = 0;
    while (pos < legacyInput.size()) {
        const std::uint8_t byte = legacyInput[pos];
        if (IsWhitespaceByte(byte)) {
            visual.push_back(static_cast<char16_t>(byte));
            ++pos;
            continue;
        }

        bool matched = false;
        for (const auto& entry : entries_) {
            const std::size_t len = entry.legacyBytes.size();
            if (pos + len <= legacyInput.size() &&
                std::equal(entry.legacyBytes.begin(), entry.legacyBytes.end(),
                           legacyInput.begin() + static_cast<std::ptrdiff_t>(pos))) {
                visual.append(entry.unicodeText);
                pos += len;
                matched = true;
                break;
            }
        }

        if (!matched) {
            ++result.unmappedCount;
            ++pos;
        }
    }

    result.unicodeText = ReorderVisualToLogicalPreKar(visual);
    if (result.unmappedCount > 0) {
        result.status = Status::MakeError(
            StatusCode::EncodingError,
            "One or more legacy Bijoy ANSI bytes had no entry in the loaded mapping table.");
    }
    return result;
}

EncodingConversionResult EncodingConverter::ConvertFromUnicode(
    std::u16string_view unicodeInput) const {
    EncodingConversionResult result;
    if (unicodeInput.empty()) {
        return result;
    }

    bool allWhitespace = true;
    for (char16_t ch : unicodeInput) {
        if (!IsWhitespaceChar(ch)) {
            allWhitespace = false;
            break;
        }
    }
    if (allWhitespace) {
        result.legacyBytes.reserve(unicodeInput.size());
        for (char16_t ch : unicodeInput) {
            result.legacyBytes.push_back(static_cast<std::uint8_t>(ch));
        }
        return result;
    }

    if (!hasVerifiedTable_) {
        result.status = Status::MakeError(
            StatusCode::Unsupported,
            "No verified SutonnyMJ legacy ANSI mapping table loaded. Load a verified table before converting Unicode to legacy Bijoy bytes.");
        result.unmappedCount = unicodeInput.size();
        return result;
    }

    // Build longest-Unicode-first index locally without modifying const state.
    std::vector<const LegacyEncodingEntry*> byUnicode;
    byUnicode.reserve(entries_.size());
    for (const auto& entry : entries_) {
        byUnicode.push_back(&entry);
    }
    std::sort(byUnicode.begin(), byUnicode.end(),
              [](const LegacyEncodingEntry* a, const LegacyEncodingEntry* b) {
                  return a->unicodeText.size() > b->unicodeText.size();
              });

    const std::u16string visual = ReorderLogicalToVisualPreKar(unicodeInput);
    std::size_t pos = 0;
    while (pos < visual.size()) {
        const char16_t ch = visual[pos];
        if (IsWhitespaceChar(ch)) {
            result.legacyBytes.push_back(static_cast<std::uint8_t>(ch));
            ++pos;
            continue;
        }

        bool matched = false;
        for (const LegacyEncodingEntry* entry : byUnicode) {
            const std::size_t len = entry->unicodeText.size();
            if (pos + len <= visual.size() && visual.substr(pos, len) == entry->unicodeText) {
                result.legacyBytes.insert(result.legacyBytes.end(),
                                          entry->legacyBytes.begin(),
                                          entry->legacyBytes.end());
                pos += len;
                matched = true;
                break;
            }
        }

        if (!matched) {
            ++result.unmappedCount;
            ++pos;
        }
    }

    if (result.unmappedCount > 0) {
        result.status = Status::MakeError(
            StatusCode::EncodingError,
            "One or more Unicode sequences had no entry in the loaded Bijoy mapping table.");
    }
    return result;
}

std::u16string EncodingConverter::ReorderLogicalToVisualPreKar(std::u16string_view logical) {
    std::u16string out;
    out.reserve(logical.size());

    std::size_t pos = 0;
    while (pos < logical.size()) {
        if (KeyMapping::IsConsonantChar(logical[pos])) {
            const std::size_t clusterEnd = ConsumeConsonantCluster(logical, pos);
            if (clusterEnd < logical.size()) {
                const char16_t matra = logical[clusterEnd];
                if (KeyMapping::IsPreKar(matra)) {
                    out.push_back(matra);
                    out.append(logical.substr(pos, clusterEnd - pos));
                    pos = clusterEnd + 1;
                    continue;
                }
                // Decompose ো -> ে + cluster + া, ৌ -> ে + cluster + ৗ for visual order.
                if (matra == kCarO) {
                    out.push_back(kCarE);
                    out.append(logical.substr(pos, clusterEnd - pos));
                    out.push_back(kCarA);
                    pos = clusterEnd + 1;
                    continue;
                }
                if (matra == kCarOU) {
                    out.push_back(kCarE);
                    out.append(logical.substr(pos, clusterEnd - pos));
                    out.push_back(kAuMark);
                    pos = clusterEnd + 1;
                    continue;
                }
            }
            out.append(logical.substr(pos, clusterEnd - pos));
            pos = clusterEnd;
            continue;
        }

        out.push_back(logical[pos]);
        ++pos;
    }

    return out;
}

std::u16string EncodingConverter::ReorderVisualToLogicalPreKar(std::u16string_view visual) {
    std::u16string out;
    out.reserve(visual.size());

    std::size_t pos = 0;
    while (pos < visual.size()) {
        if (KeyMapping::IsPreKar(visual[pos]) && pos + 1 < visual.size() &&
            KeyMapping::IsConsonantChar(visual[pos + 1])) {
            const char16_t preKar = visual[pos];
            const std::size_t clusterStart = pos + 1;
            const std::size_t clusterEnd = ConsumeConsonantCluster(visual, clusterStart);
            out.append(visual.substr(clusterStart, clusterEnd - clusterStart));

            // Recombine ে + cluster + া -> cluster + ো, ে + cluster + ৗ -> cluster + ৌ.
            if (preKar == kCarE && clusterEnd < visual.size()) {
                if (visual[clusterEnd] == kCarA) {
                    out.push_back(kCarO);
                    pos = clusterEnd + 1;
                    continue;
                }
                if (visual[clusterEnd] == kAuMark) {
                    out.push_back(kCarOU);
                    pos = clusterEnd + 1;
                    continue;
                }
            }

            out.push_back(preKar);
            pos = clusterEnd;
            continue;
        }

        out.push_back(visual[pos]);
        ++pos;
    }

    return out;
}

}  // namespace probhat_feri::bijoy
