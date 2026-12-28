#pragma once

#include "CommonTypes.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace probhat_feri {

struct EncodingConversionResult {
    Status status = Status::Ok();
    std::u16string unicodeText;
    std::vector<std::uint8_t> legacyBytes;
    std::size_t unmappedCount = 0;

    [[nodiscard]] bool IsOk() const noexcept {
        return status.IsOk();
    }
};

// Independent encoding conversion contract (for example, Bijoy legacy ANSI <-> Unicode).
// Must remain strictly decoupled from PROBHAT FERI Unicode composition rules.
class IEncodingConverter {
public:
    virtual ~IEncodingConverter() = default;

    [[nodiscard]] virtual EncodingType GetSourceEncoding() const noexcept = 0;
    [[nodiscard]] virtual EncodingType GetTargetEncoding() const noexcept = 0;

    [[nodiscard]] virtual EncodingConversionResult ConvertToUnicode(
        const std::vector<std::uint8_t>& legacyInput) const = 0;

    [[nodiscard]] virtual EncodingConversionResult ConvertFromUnicode(
        std::u16string_view unicodeInput) const = 0;
};

}  // namespace probhat_feri
