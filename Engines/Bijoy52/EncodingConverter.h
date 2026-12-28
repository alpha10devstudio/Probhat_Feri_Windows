#pragma once

#include "EncodingInterface.h"

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace probhat_feri::bijoy {

// Single verified mapping entry between a legacy Bijoy ANSI byte sequence
// (e.g. SutonnyMJ CP1252) and a Unicode UTF-16 sequence.
struct LegacyEncodingEntry {
    std::vector<std::uint8_t> legacyBytes;
    std::u16string unicodeText;
};

// Independent Bijoy Legacy ANSI <-> Unicode converter implementing IEncodingConverter.
// IMPORTANT: The attached "বিজয় নির্দেশিকা ২০২৫ সংস্করণ" PDF contains the keyboard layout
// and typing rules, NOT the binary SutonnyMJ CP1252 byte-code table. Therefore no byte
// mappings are fabricated. A verified/authorized SutonnyMJ mapping table can be loaded
// via LoadMappingTable(). Until loaded, Bengali conversions explicitly return
// StatusCode::Unsupported while visual<->logical pre-kar reordering helpers remain usable.
class EncodingConverter final : public IEncodingConverter {
public:
    EncodingConverter();

    [[nodiscard]] EncodingType GetSourceEncoding() const noexcept override;
    [[nodiscard]] EncodingType GetTargetEncoding() const noexcept override;

    // Converts legacy Bijoy ANSI bytes to logical Unicode UTF-16.
    [[nodiscard]] EncodingConversionResult ConvertToUnicode(
        const std::vector<std::uint8_t>& legacyInput) const override;

    // Converts logical Unicode UTF-16 to legacy Bijoy ANSI bytes.
    [[nodiscard]] EncodingConversionResult ConvertFromUnicode(
        std::u16string_view unicodeInput) const override;

    // Plugs in a verified legacy ANSI <-> Unicode mapping table (e.g. SutonnyMJ CP1252).
    Status LoadMappingTable(std::vector<LegacyEncodingEntry> entries);
    void ClearCustomTable() noexcept;

    [[nodiscard]] bool HasVerifiedLegacyTable() const noexcept;
    [[nodiscard]] std::size_t GetTableEntryCount() const noexcept;

    // Pure Unicode helper: converts logical Bengali order (ক + ি) to visual pre-kar order (ি + ক).
    [[nodiscard]] static std::u16string ReorderLogicalToVisualPreKar(std::u16string_view logical);

    // Pure Unicode helper: converts visual pre-kar order (ি + ক) to logical Bengali order (ক + ি).
    [[nodiscard]] static std::u16string ReorderVisualToLogicalPreKar(std::u16string_view visual);

private:
    static bool IsWhitespaceByte(std::uint8_t byte) noexcept;
    static bool IsWhitespaceChar(char16_t ch) noexcept;

    std::vector<LegacyEncodingEntry> entries_;
    bool hasVerifiedTable_ = false;
};

}  // namespace probhat_feri::bijoy
