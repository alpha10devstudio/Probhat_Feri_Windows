#pragma once

#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace probhat_feri::bijoy {

// Special semantic action for verified Bijoy 52 keys that are not plain character inserts.
enum class BijoyKeyAction : std::uint8_t {
    Text = 0,       // Insert literal text (subject to composition rules)
    LinkKey = 1,    // 'g' key: hasanta (্) + activates link layer for next key
    Reph = 2,       // 'Shift+A': Bijoy post-consonant reph marker (moves র + ্ before cluster)
    RaPhala = 3,    // 'z': র-ফলা (্ + র)
    YaPhala = 4     // 'Shift+Z': য-ফলা (্ + য)
};

// Verified against official "বিজয় নির্দেশিকা ২০২৫ সংস্করণ"
// (Bijoy_Bangla_Typing_Nirdeshika__1__25926290.pdf, pp. 2, 4-5, 9-12, 27).
struct BijoyKeyEntry {
    std::uint32_t virtualKey = 0;         // Windows VK_* code
    std::string_view keyLabel;            // Physical key name (e.g. "KeyJ", "Digit4", "OEM_5")
    std::u16string_view baseText;         // Unshifted output
    std::u16string_view shiftText;        // Shifted output
    std::u16string_view linkBaseText;     // Output after Link key ('g') + unshifted
    std::u16string_view linkShiftText;    // Output after Link key ('g') + shifted
    BijoyKeyAction baseAction = BijoyKeyAction::Text;
    BijoyKeyAction shiftAction = BijoyKeyAction::Text;
    bool baseVerified = true;
    bool shiftVerified = true;
    std::string_view sourceReference;     // PDF page verification note
};

struct BijoyResolvedKey {
    BijoyKeyAction action = BijoyKeyAction::Text;
    std::u16string_view text;
    bool usedLinkLayer = false;
    bool verified = true;
};

// Completely independent Bijoy 52 key mapping table.
// Shares zero tables or logic with PROBHAT FERI.
class KeyMapping {
public:
    static constexpr std::uint32_t kVkLinkKey = 0x47u;       // 'G'
    static constexpr std::uint32_t kVkOem1 = 0xBAu;          // ; :
    static constexpr std::uint32_t kVkOemPlus = 0xBBu;       // = +
    static constexpr std::uint32_t kVkOemComma = 0xBCu;      // , <
    static constexpr std::uint32_t kVkOemMinus = 0xBDu;      // - _
    static constexpr std::uint32_t kVkOemPeriod = 0xBEu;     // . >
    static constexpr std::uint32_t kVkOem2 = 0xBFu;          // / ?
    static constexpr std::uint32_t kVkOem3 = 0xC0u;          // ` ~
    static constexpr std::uint32_t kVkOem4 = 0xDBu;          // [ {
    static constexpr std::uint32_t kVkOem5 = 0xDCu;          // \ |
    static constexpr std::uint32_t kVkOem6 = 0xDDu;          // ] }
    static constexpr std::uint32_t kVkOem7 = 0xDEu;          // ' "

    static constexpr char16_t kHasanta = u'\u09CD';
    static constexpr char16_t kZwj = u'\u200D';
    static constexpr char16_t kNukta = u'\u09BC';

    [[nodiscard]] static const std::vector<BijoyKeyEntry>& GetAlphaMappings();
    [[nodiscard]] static const std::vector<BijoyKeyEntry>& GetDigitMappings();
    [[nodiscard]] static const std::vector<BijoyKeyEntry>& GetPunctuationMappings();
    [[nodiscard]] static const std::vector<std::string_view>& GetUnverifiedItems();

    [[nodiscard]] static const BijoyKeyEntry* FindEntry(std::uint32_t virtualKey) noexcept;

    [[nodiscard]] static std::optional<BijoyResolvedKey> ResolveVirtualKey(
        std::uint32_t virtualKey,
        bool shifted,
        bool afterLinkKey,
        bool useBengaliDigits = true,
        bool enableLinkKeyVowels = true) noexcept;

    [[nodiscard]] static bool IsConsonantChar(char16_t ch) noexcept;
    [[nodiscard]] static bool IsPreKar(char16_t ch) noexcept;
    [[nodiscard]] static bool IsCombiningMark(char16_t ch) noexcept;
};

}  // namespace probhat_feri::bijoy
