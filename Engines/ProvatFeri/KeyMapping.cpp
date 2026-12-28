#include "KeyMapping.h"

namespace probhat_feri::provat {

const std::vector<BanglaKeyEntry>& KeyMapping::GetAlphaMappings() {
    // Exact 26 alpha key mappings ported from ProbhatBanglaLayout.kt.
    static const std::vector<BanglaKeyEntry> kMappings = {
        {0x51u, "KeyQ", u"ঙ", u"ং", false, "Under review in Android source"},
        {0x57u, "KeyW", u"য", u"য়", false, "Under review in Android source"},
        {0x45u, "KeyE", u"ড", u"ঢ", true, ""},
        {0x52u, "KeyR", u"প", u"ফ", true, ""},
        {0x54u, "KeyT", u"ট", u"ঠ", true, ""},
        {0x59u, "KeyY", u"চ", u"ছ", true, ""},
        {0x55u, "KeyU", u"জ", u"ঝ", true, ""},
        {0x49u, "KeyI", u"হ", u"ঞ", true, ""},
        {0x4Fu, "KeyO", u"গ", u"ঘ", true, ""},
        {0x50u, "KeyP", u"ড়", u"ঢ়", false, "Under review in Android source"},

        {0x41u, "KeyA", u"ৃ", u"ৎ", true, "ৃ (Base) / ৎ standalone U+09CE (Shift+A)"},
        {0x53u, "KeyS", u"ু", u"ূ", true, ""},
        {0x44u, "KeyD", u"ি", u"ী", true, ""},
        {0x46u, "KeyF", u"া", u"অ", false, "Under review in Android source"},
        {0x47u, "KeyG", u"্", u"।", true, "্ (Base) / Danda । (Shift+G)"},
        {0x48u, "KeyH", u"ব", u"ভ", true, ""},
        {0x4Au, "KeyJ", u"ক", u"খ", true, ""},
        {0x4Bu, "KeyK", u"ত", u"থ", true, ""},
        {0x4Cu, "KeyL", u"দ", u"ধ", true, ""},

        {0x5Au, "KeyZ", u"ঁ", u"ঃ", true, "ঁ (Base) / ঃ (Shift+Z)"},
        {0x58u, "KeyX", u"\u09CB", u"\u09CC", true, "ো (Base) / ৌ (Shift+X)"},
        {0x43u, "KeyC", u"ে", u"ৈ", true, ""},
        {0x56u, "KeyV", u"র", u"ল", true, ""},
        {0x42u, "KeyB", u"ন", u"ণ", true, ""},
        {0x4Eu, "KeyN", u"স", u"ষ", true, ""},
        {0x4Du, "KeyM", u"ম", u"শ", true, ""},
    };
    return kMappings;
}

const std::vector<std::u16string_view>& KeyMapping::GetBengaliDigits() {
    static const std::vector<std::u16string_view> kDigits = {
        u"১", u"২", u"৩", u"৪", u"৫", u"৬", u"৭", u"৮", u"৯", u"০"
    };
    return kDigits;
}

const std::vector<std::string_view>& KeyMapping::GetUnverifiedItems() {
    static const std::vector<std::string_view> kUnverified = {
        "KeyQ shift: ং (needs review)",
        "KeyW shift: য় (needs review)",
        "KeyP base/shift: ড় / ঢ় (needs review)",
        "KeyF shift: অ (needs review)",
        "Bangla Number-row Shift layer: unmapped",
        "Physical keyboard Bangla punctuation keys ([ ] \\ ' ; , . /): unmapped",
    };
    return kUnverified;
}

const BanglaKeyEntry* KeyMapping::FindAlphaEntry(std::uint32_t virtualKey) noexcept {
    const auto& mappings = GetAlphaMappings();
    for (const auto& entry : mappings) {
        if (entry.virtualKey == virtualKey) {
            return &entry;
        }
    }
    return nullptr;
}

std::optional<std::u16string_view> KeyMapping::MapVirtualKey(std::uint32_t virtualKey,
                                                             bool shifted,
                                                             bool useBengaliDigits) noexcept {
    // Unshifted digits '0'..'9' match Android ProbhatFeriImeService.mapPhysicalKeyToBangla.
    if (useBengaliDigits && !shifted && virtualKey >= 0x30u && virtualKey <= 0x39u) {
        const auto& digits = GetBengaliDigits();
        const std::size_t idx = (virtualKey == 0x30u) ? 9u : static_cast<std::size_t>(virtualKey - 0x31u);
        if (idx < digits.size()) {
            return digits[idx];
        }
    }

    const BanglaKeyEntry* entry = FindAlphaEntry(virtualKey);
    if (entry == nullptr) {
        return std::nullopt;
    }

    return shifted ? entry->shiftText : entry->baseText;
}

bool KeyMapping::IsCombiningMark(char16_t ch) noexcept {
    const std::uint32_t code = static_cast<std::uint32_t>(ch);
    return (code >= 0x0981u && code <= 0x0983u) ||
           code == 0x09BCu ||
           (code >= 0x09BEu && code <= 0x09CDu) ||
           code == 0x09D7u;
}

bool KeyMapping::IsConsonantChar(char16_t ch) noexcept {
    const std::uint32_t code = static_cast<std::uint32_t>(ch);
    return (code >= 0x0995u && code <= 0x09B9u) ||
           (code >= 0x09DCu && code <= 0x09DFu);
}

}  // namespace probhat_feri::provat
