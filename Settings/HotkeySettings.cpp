#include "HotkeySettings.h"

#include <algorithm>
#include <cctype>

namespace probhat_feri::settings {

namespace {

const HotkeyBinding kEmptyBinding{};

[[nodiscard]] std::string ToLowerAscii(std::string_view input) {
    std::string out(input);
    std::transform(out.begin(), out.end(), out.begin(), [](char ch) {
        return static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    });
    return out;
}

[[nodiscard]] Status ValidateSingleBinding(const HotkeyBinding& b, EngineId expectedEngine) {
    if (b.targetEngine != expectedEngine || !b.IsValid()) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Hotkey binding is invalid for target engine.");
    }
    const ModifierFlags chord = HotkeyManager::NormalizeChordModifiers(b.modifiers);
    if (chord == ModifierFlags::None) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Engine switching hotkeys must include at least one modifier key (Ctrl/Alt/Shift).");
    }
    return Status::Ok();
}

}  // namespace

HotkeySettings HotkeySettings::CreateDefault() {
    HotkeySettings s;
    s.provatFeri = HotkeyManager::GetDefaultBinding(EngineId::ProvatFeri);
    s.bijoy52 = HotkeyManager::GetDefaultBinding(EngineId::Bijoy52);
    s.english = HotkeyManager::GetDefaultBinding(EngineId::English);
    return s;
}

const HotkeyBinding& HotkeySettings::GetBinding(EngineId id) const noexcept {
    switch (id) {
        case EngineId::ProvatFeri:
            return provatFeri;
        case EngineId::Bijoy52:
            return bijoy52;
        case EngineId::English:
            return english;
        case EngineId::None:
        default:
            return kEmptyBinding;
    }
}

Status HotkeySettings::SetBinding(const HotkeyBinding& binding) {
    if (!allowUserCustomization) {
        return Status::MakeError(
            StatusCode::Unsupported, "Hotkey customization is disabled in settings.");
    }

    const Status singleStatus = ValidateSingleBinding(binding, binding.targetEngine);
    if (!singleStatus.IsOk()) {
        return singleStatus;
    }

    HotkeyBinding normalized = binding;
    if (normalized.displayText.empty()) {
        normalized.displayText = FormatDisplayText(normalized.modifiers, normalized.virtualKey);
    }

    HotkeySettings candidate = *this;
    switch (binding.targetEngine) {
        case EngineId::ProvatFeri:
            candidate.provatFeri = normalized;
            break;
        case EngineId::Bijoy52:
            candidate.bijoy52 = normalized;
            break;
        case EngineId::English:
            candidate.english = normalized;
            break;
        case EngineId::None:
        default:
            return Status::MakeError(
                StatusCode::InvalidArgument, "Target engine must be valid.");
    }

    const Status valid = candidate.Validate();
    if (!valid.IsOk()) {
        return valid;
    }

    *this = candidate;
    return Status::Ok();
}

Status HotkeySettings::ResetToDefaults() {
    provatFeri = HotkeyManager::GetDefaultBinding(EngineId::ProvatFeri);
    bijoy52 = HotkeyManager::GetDefaultBinding(EngineId::Bijoy52);
    english = HotkeyManager::GetDefaultBinding(EngineId::English);
    return Status::Ok();
}

Status HotkeySettings::Validate() const {
    Status s = ValidateSingleBinding(provatFeri, EngineId::ProvatFeri);
    if (!s.IsOk()) {
        return s;
    }
    s = ValidateSingleBinding(bijoy52, EngineId::Bijoy52);
    if (!s.IsOk()) {
        return s;
    }
    s = ValidateSingleBinding(english, EngineId::English);
    if (!s.IsOk()) {
        return s;
    }

    if (preventDuplicateRegistration) {
        if (HotkeyManager::SameChord(provatFeri, bijoy52) ||
            HotkeyManager::SameChord(provatFeri, english) ||
            HotkeyManager::SameChord(bijoy52, english)) {
            return Status::MakeError(
                StatusCode::Conflict,
                "Duplicate hotkey chord detected across input engines.");
        }
    }

    return Status::Ok();
}

Status HotkeySettings::ApplyToHotkeyManager(HotkeyManager& manager) const {
    const Status valid = Validate();
    if (!valid.IsOk()) {
        return valid;
    }

    // Snapshot existing bindings so we can roll back cleanly if any rebind fails.
    const std::vector<HotkeyBinding> previous = manager.GetAllBindings();
    const HotkeyBinding targets[] = {provatFeri, bijoy52, english};

    for (const auto& target : targets) {
        const HotkeyBinding* existing = manager.GetBinding(target.targetEngine);
        if (existing != nullptr && HotkeyManager::SameChord(*existing, target)) {
            continue;
        }
        const Status status = manager.HasBinding(target.targetEngine)
                                  ? manager.RebindHotkey(target)
                                  : manager.RegisterBinding(target);
        if (!status.IsOk()) {
            // Roll back to prior manager state without leaving partial changes.
            manager.Clear();
            for (const auto& prev : previous) {
                (void)manager.RegisterBinding(prev);
            }
            return status;
        }
    }
    return Status::Ok();
}

void HotkeySettings::CaptureFromHotkeyManager(const HotkeyManager& manager) {
    if (const auto* p = manager.GetBinding(EngineId::ProvatFeri)) {
        provatFeri = *p;
    }
    if (const auto* b = manager.GetBinding(EngineId::Bijoy52)) {
        bijoy52 = *b;
    }
    if (const auto* e = manager.GetBinding(EngineId::English)) {
        english = *e;
    }
}

std::vector<std::string> HotkeySettings::ModifiersToStrings(ModifierFlags flags) {
    std::vector<std::string> out;
    if (HasModifier(flags, ModifierFlags::Ctrl)) {
        out.emplace_back("Ctrl");
    }
    if (HasModifier(flags, ModifierFlags::Alt)) {
        out.emplace_back("Alt");
    }
    if (HasModifier(flags, ModifierFlags::Shift)) {
        out.emplace_back("Shift");
    }
    if (HasModifier(flags, ModifierFlags::Meta)) {
        out.emplace_back("Win");
    }
    return out;
}

Status HotkeySettings::StringsToModifiers(const std::vector<std::string>& names,
                                          ModifierFlags& outFlags) {
    ModifierFlags result = ModifierFlags::None;
    for (const auto& name : names) {
        const std::string lower = ToLowerAscii(name);
        if (lower == "ctrl" || lower == "control") {
            result |= ModifierFlags::Ctrl;
        } else if (lower == "alt") {
            result |= ModifierFlags::Alt;
        } else if (lower == "shift") {
            result |= ModifierFlags::Shift;
        } else if (lower == "win" || lower == "meta" || lower == "super") {
            result |= ModifierFlags::Meta;
        } else {
            return Status::MakeError(
                StatusCode::InvalidArgument, "Unknown modifier key name: " + name);
        }
    }
    outFlags = result;
    return Status::Ok();
}

std::string HotkeySettings::VirtualKeyToLabel(std::uint32_t vk) {
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        return std::string(1, static_cast<char>(vk));
    }
    if (vk >= 0x70u && vk <= 0x7Bu) {
        return "F" + std::to_string(vk - 0x70u + 1u);
    }
    if (vk == 0x20u) {
        return "Space";
    }
    return "VK_" + std::to_string(vk);
}

std::uint32_t HotkeySettings::LabelToVirtualKey(const std::string& label) noexcept {
    if (label.size() == 1) {
        const char upper = static_cast<char>(std::toupper(static_cast<unsigned char>(label[0])));
        if ((upper >= 'A' && upper <= 'Z') || (upper >= '0' && upper <= '9')) {
            return static_cast<std::uint32_t>(upper);
        }
        return 0;
    }
    const std::string lower = ToLowerAscii(label);
    if (lower == "space") {
        return 0x20u;
    }
    if (lower.size() >= 2 && lower[0] == 'f') {
        unsigned int num = 0;
        for (std::size_t i = 1; i < lower.size(); ++i) {
            if (!std::isdigit(static_cast<unsigned char>(lower[i]))) {
                return 0;
            }
            num = num * 10u + static_cast<unsigned int>(lower[i] - '0');
        }
        if (num >= 1u && num <= 12u) {
            return 0x70u + (num - 1u);
        }
        return 0;
    }
    if (lower.rfind("vk_", 0) == 0 && lower.size() > 3) {
        std::uint32_t vk = 0;
        for (std::size_t i = 3; i < lower.size(); ++i) {
            if (!std::isdigit(static_cast<unsigned char>(lower[i]))) {
                return 0;
            }
            vk = vk * 10u + static_cast<std::uint32_t>(lower[i] - '0');
        }
        return (vk <= 0xFFu) ? vk : 0;
    }
    return 0;
}

std::string HotkeySettings::FormatDisplayText(ModifierFlags flags, std::uint32_t virtualKey) {
    std::string out;
    for (const auto& mod : ModifiersToStrings(flags)) {
        if (!out.empty()) {
            out += " + ";
        }
        out += mod;
    }
    if (!out.empty()) {
        out += " + ";
    }
    out += VirtualKeyToLabel(virtualKey);
    return out;
}

bool HotkeySettings::operator==(const HotkeySettings& other) const noexcept {
    return allowUserCustomization == other.allowUserCustomization &&
           preventDuplicateRegistration == other.preventDuplicateRegistration &&
           reportConflictsWithoutSilentOverride == other.reportConflictsWithoutSilentOverride &&
           altGrAware == other.altGrAware &&
           HotkeyManager::SameChord(provatFeri, other.provatFeri) &&
           HotkeyManager::SameChord(bijoy52, other.bijoy52) &&
           HotkeyManager::SameChord(english, other.english) &&
           provatFeri.displayText == other.provatFeri.displayText &&
           bijoy52.displayText == other.bijoy52.displayText &&
           english.displayText == other.english.displayText;
}

}  // namespace probhat_feri::settings
