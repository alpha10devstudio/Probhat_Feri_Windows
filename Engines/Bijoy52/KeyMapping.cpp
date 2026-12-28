#include "KeyMapping.h"

namespace probhat_feri::bijoy {

const std::vector<BijoyKeyEntry>& KeyMapping::GetAlphaMappings() {
    // All 26 alpha keys verified directly from official "বিজয় নির্দেশিকা ২০২৫ সংস্করণ"
    // (PDF pp. 2, 4-5, 9-11).
    static const std::vector<BijoyKeyEntry> kAlpha = {
        {0x51u, "KeyQ", u"ঙ", u"ং", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 4-5, 11"},
        {0x57u, "KeyW", u"য", u"য়", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 5, 11"},
        {0x45u, "KeyE", u"ড", u"ঢ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 4"},
        {0x52u, "KeyR", u"প", u"ফ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 5"},
        {0x54u, "KeyT", u"ট", u"ঠ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 4"},
        {0x59u, "KeyY", u"চ", u"ছ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 4"},
        {0x55u, "KeyU", u"জ", u"ঝ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 4"},
        {0x49u, "KeyI", u"হ", u"ঞ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 4-5"},
        {0x4Fu, "KeyO", u"গ", u"ঘ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 4"},
        {0x50u, "KeyP", u"ড়", u"ঢ়", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 5, 11"},

        // A: ৃ (base), রেফ (Shift+A, PDF p. 9), ঋ (g+a, PDF p. 4)
        {0x41u, "KeyA", u"ৃ", u"", u"ঋ", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Reph, true, true, "PDF pp. 4, 9, 27"},
        // S: ু (base), ূ (shift), উ (g+s), ঊ (g+Shift+s)
        {0x53u, "KeyS", u"ু", u"ূ", u"উ", u"ঊ",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 4"},
        // D: ি (base), ী (shift), ই (g+d), ঈ (g+Shift+d)
        {0x44u, "KeyD", u"ি", u"ী", u"ই", u"ঈ",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 4"},
        // F: া (base), অ (shift), আ (g+f)
        {0x46u, "KeyF", u"া", u"অ", u"আ", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 4"},
        // G: link key / hasanta (base), দাঁড়ি । (shift), ॥ (g+Shift+G)
        {0x47u, "KeyG", u"\u09CD", u"।", u"", u"॥",
         BijoyKeyAction::LinkKey, BijoyKeyAction::Text, true, true, "PDF pp. 4, 11"},
        {0x48u, "KeyH", u"ব", u"ভ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 5"},
        {0x4Au, "KeyJ", u"ক", u"খ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 4"},
        {0x4Bu, "KeyK", u"ত", u"থ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 5"},
        {0x4Cu, "KeyL", u"দ", u"ধ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 5"},

        // Z: র-ফলা (z), য-ফলা (Shift+z)
        {0x5Au, "KeyZ", u"\u09CD\u09B0", u"\u09CD\u09AF", u"", u"",
         BijoyKeyAction::RaPhala, BijoyKeyAction::YaPhala, true, true, "PDF pp. 9, 11"},
        // X: ও (base), ৗ au-length mark (Shift+x, PDF p. 4), ঔ (g+Shift+x)
        {0x58u, "KeyX", u"ও", u"\u09D7", u"", u"ঔ",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 2, 4"},
        // C: ে (base), ৈ (shift), এ (g+c), ঐ (g+Shift+c)
        {0x43u, "KeyC", u"ে", u"ৈ", u"এ", u"ঐ",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 4"},
        // V: র (base), ল (shift), ল-ফলা (g+Shift+v, PDF p. 11)
        {0x56u, "KeyV", u"র", u"ল", u"", u"\u09CD\u09B2",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 5, 11"},
        {0x42u, "KeyB", u"ন", u"ণ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 4-5"},
        {0x4Eu, "KeyN", u"স", u"ষ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 5"},
        {0x4Du, "KeyM", u"ম", u"শ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 5"},
    };
    return kAlpha;
}

const std::vector<BijoyKeyEntry>& KeyMapping::GetDigitMappings() {
    // Verified from PDF pp. 2, 5, 11-12.
    // Shift+6 is omitted from the p. 11 Shift list (only g+Shift+6 = ৠ is listed),
    // so Shift+6 is marked shiftVerified = false and left empty rather than guessed.
    static const std::vector<BijoyKeyEntry> kDigits = {
        {0x31u, "Digit1", u"১", u"!", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 11"},
        {0x32u, "Digit2", u"২", u"@", u"", u"°",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 11"},
        {0x33u, "Digit3", u"৩", u"#", u"", u"ঽ",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 11-12"},
        {0x34u, "Digit4", u"৪", u"৳", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 11"},
        {0x35u, "Digit5", u"৫", u"%", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 11"},
        {0x36u, "Digit6", u"৬", u"", u"", u"ৠ",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, false,
         "Base ৬ & g+Shift+6 (ৠ) verified PDF p. 11; plain Shift+6 unverified"},
        {0x37u, "Digit7", u"৭", u"ঁ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 5, 11"},
        {0x38u, "Digit8", u"৮", u"*", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 11"},
        {0x39u, "Digit9", u"৯", u"(", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 11"},
        {0x30u, "Digit0", u"০", u")", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 11"},
    };
    return kDigits;
}

const std::vector<BijoyKeyEntry>& KeyMapping::GetPunctuationMappings() {
    // Verified from PDF pp. 2, 5, 10-12.
    static const std::vector<BijoyKeyEntry> kPunctuation = {
        // \ -> ৎ (base), ঃ (shift)
        {kVkOem5, "OEM_5", u"ৎ", u"ঃ", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 5, 11"},
        {kVkOem4, "OEM_4", u"[", u"{", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 10"},
        {kVkOem6, "OEM_6", u"]", u"}", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 10"},
        {kVkOem1, "OEM_1", u";", u":", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 11"},
        {kVkOem7, "OEM_7", u"'", u"\"", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 11"},
        // g + , = Assamese Wa (ৱ, U+09F1, PDF p. 11)
        {kVkOemComma, "OEM_COMMA", u",", u"<", u"ৱ", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 2, 11-12"},
        // g + . = Assamese Ra (ৰ, U+09F0, PDF p. 12)
        {kVkOemPeriod, "OEM_PERIOD", u".", u">", u"ৰ", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 2, 11-12"},
        {kVkOem2, "OEM_2", u"/", u"?", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 11"},
        {kVkOem3, "OEM_3", u"`", u"~", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF p. 10"},
        // - base, — shift, × (g+-), ÷ (g+_)
        {kVkOemMinus, "OEM_MINUS", u"-", u"\u2014", u"\u00D7", u"\u00F7",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 10-11"},
        {kVkOemPlus, "OEM_PLUS", u"=", u"+", u"", u"",
         BijoyKeyAction::Text, BijoyKeyAction::Text, true, true, "PDF pp. 10-11"},
    };
    return kPunctuation;
}

const std::vector<std::string_view>& KeyMapping::GetUnverifiedItems() {
    static const std::vector<std::string_view> kUnverified = {
        "Digit6 Shift layer (plain Shift+6): omitted from PDF p. 11 table",
        "Historical/ancient Bijoy 2024/2025 symbols without standard Unicode code points (g+1..0, g+Shift+1/4/5/7/8/9/0, g+;, g+')",
        "SutonnyMJ legacy ANSI (CP1252) binary byte mapping table: not included in PDF; requires verified table for ClassicAnsi mode",
    };
    return kUnverified;
}

const BijoyKeyEntry* KeyMapping::FindEntry(std::uint32_t virtualKey) noexcept {
    for (const auto& entry : GetAlphaMappings()) {
        if (entry.virtualKey == virtualKey) {
            return &entry;
        }
    }
    for (const auto& entry : GetDigitMappings()) {
        if (entry.virtualKey == virtualKey) {
            return &entry;
        }
    }
    for (const auto& entry : GetPunctuationMappings()) {
        if (entry.virtualKey == virtualKey) {
            return &entry;
        }
    }
    return nullptr;
}

std::optional<BijoyResolvedKey> KeyMapping::ResolveVirtualKey(
    std::uint32_t virtualKey,
    bool shifted,
    bool afterLinkKey,
    bool useBengaliDigits,
    bool enableLinkKeyVowels) noexcept {
    const BijoyKeyEntry* entry = FindEntry(virtualKey);
    if (entry == nullptr) {
        return std::nullopt;
    }

    // If Bengali digits are disabled, let digit keys pass through untouched (unless g-link layer applies).
    if (!useBengaliDigits && !afterLinkKey && virtualKey >= 0x30u && virtualKey <= 0x39u) {
        return std::nullopt;
    }

    // Link layer ('g' + key) has priority when defined in the Bijoy 2025 manual.
    if (afterLinkKey && enableLinkKeyVowels) {
        const std::u16string_view linkOut = shifted ? entry->linkShiftText : entry->linkBaseText;
        if (!linkOut.empty()) {
            return BijoyResolvedKey{BijoyKeyAction::Text, linkOut, true, true};
        }
    }

    const BijoyKeyAction action = shifted ? entry->shiftAction : entry->baseAction;
    const bool verified = shifted ? entry->shiftVerified : entry->baseVerified;
    const std::u16string_view text = shifted ? entry->shiftText : entry->baseText;

    // Leave unverified empty slots unmapped so we never emit fabricated output.
    if (action == BijoyKeyAction::Text && text.empty()) {
        return std::nullopt;
    }

    return BijoyResolvedKey{action, text, false, verified};
}

bool KeyMapping::IsConsonantChar(char16_t ch) noexcept {
    const std::uint32_t code = static_cast<std::uint32_t>(ch);
    return (code >= 0x0995u && code <= 0x09B9u) ||
           (code >= 0x09DCu && code <= 0x09DFu) ||
           code == 0x09F0u ||  // Assamese Ra (ৰ)
           code == 0x09F1u;    // Assamese Wa (ৱ)
}

bool KeyMapping::IsPreKar(char16_t ch) noexcept {
    return ch == u'\u09BF' ||  // ি
           ch == u'\u09C7' ||  // ে
           ch == u'\u09C8';    // ৈ
}

bool KeyMapping::IsCombiningMark(char16_t ch) noexcept {
    const std::uint32_t code = static_cast<std::uint32_t>(ch);
    return (code >= 0x0981u && code <= 0x0983u) ||
           code == 0x09BCu ||
           (code >= 0x09BEu && code <= 0x09CDu) ||
           code == 0x09D7u;
}

}  // namespace probhat_feri::bijoy
