#include "Win32HotkeyBackend.h"

namespace probhat_feri::ime {

namespace {

#ifdef _WIN32
constexpr std::uint32_t kModAlt = MOD_ALT;
constexpr std::uint32_t kModControl = MOD_CONTROL;
constexpr std::uint32_t kModShift = MOD_SHIFT;
constexpr std::uint32_t kModWin = MOD_WIN;
constexpr std::uint32_t kModNoRepeat = MOD_NOREPEAT;
#else
constexpr std::uint32_t kModAlt = 0x0001u;
constexpr std::uint32_t kModControl = 0x0002u;
constexpr std::uint32_t kModShift = 0x0004u;
constexpr std::uint32_t kModWin = 0x0008u;
constexpr std::uint32_t kModNoRepeat = 0x4000u;
#endif

}  // namespace

Win32HotkeyBackend::~Win32HotkeyBackend() {
    UnregisterAll();
}

#ifdef _WIN32
void Win32HotkeyBackend::SetTargetWindow(HWND hwnd) noexcept {
    targetWindow_ = hwnd;
}

HWND Win32HotkeyBackend::GetTargetWindow() const noexcept {
    return targetWindow_;
}
#endif

std::uint32_t Win32HotkeyBackend::ToWin32Modifiers(ModifierFlags flags,
                                                   bool noRepeat) noexcept {
    std::uint32_t mods = 0u;
    if (HasModifier(flags, ModifierFlags::Alt)) {
        mods |= kModAlt;
    }
    if (HasModifier(flags, ModifierFlags::Ctrl)) {
        mods |= kModControl;
    }
    if (HasModifier(flags, ModifierFlags::Shift)) {
        mods |= kModShift;
    }
    if (HasModifier(flags, ModifierFlags::Meta)) {
        mods |= kModWin;
    }
    if (noRepeat) {
        mods |= kModNoRepeat;
    }
    return mods;
}

int Win32HotkeyBackend::GetWin32HotkeyId(EngineId targetEngine) noexcept {
    switch (targetEngine) {
        case EngineId::ProvatFeri:
            return kHotkeyIdProvatFeri;
        case EngineId::Bijoy52:
            return kHotkeyIdBijoy52;
        case EngineId::English:
            return kHotkeyIdEnglish;
        case EngineId::None:
        default:
            return 0;
    }
}

EngineId Win32HotkeyBackend::EngineIdFromWin32HotkeyId(int hotkeyId) noexcept {
    switch (hotkeyId) {
        case kHotkeyIdProvatFeri:
            return EngineId::ProvatFeri;
        case kHotkeyIdBijoy52:
            return EngineId::Bijoy52;
        case kHotkeyIdEnglish:
            return EngineId::English;
        default:
            return EngineId::None;
    }
}

Status Win32HotkeyBackend::RegisterSystemHotkey(const HotkeyBinding& binding) {
    const int hotkeyId = GetWin32HotkeyId(binding.targetEngine);
    if (hotkeyId == 0 || !binding.IsValid()) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Invalid engine or virtual key for Win32 hotkey registration.");
    }

    if (registeredIds_.contains(binding.targetEngine)) {
        return Status::MakeError(
            StatusCode::Conflict,
            "Win32 hotkey already registered for engine: " +
                std::string(EngineIdToEnglishName(binding.targetEngine)));
    }

#ifdef _WIN32
    const UINT winMods = static_cast<UINT>(ToWin32Modifiers(binding.modifiers, true));
    const UINT vk = static_cast<UINT>(binding.virtualKey);
    if (!RegisterHotKey(targetWindow_, hotkeyId, winMods, vk)) {
        const DWORD err = GetLastError();
        if (err == ERROR_HOTKEY_ALREADY_REGISTERED) {
            return Status::MakeError(
                StatusCode::Conflict,
                "Shortcut '" + binding.displayText +
                    "' is already occupied by another Windows application.");
        }
        return Status::MakeError(
            StatusCode::InternalError,
            "RegisterHotKey failed for '" + binding.displayText +
                "' (Win32 error " + std::to_string(err) + ").");
    }
    registeredIds_.emplace(binding.targetEngine, hotkeyId);
    return Status::Ok();
#else
    (void)binding;
    return Status::MakeError(
        StatusCode::Unsupported,
        "Win32 RegisterHotKey is only available on Microsoft Windows.");
#endif
}

void Win32HotkeyBackend::UnregisterSystemHotkey(EngineId targetEngine) {
    const auto it = registeredIds_.find(targetEngine);
    if (it == registeredIds_.end()) {
        return;
    }
#ifdef _WIN32
    (void)UnregisterHotKey(targetWindow_, it->second);
#endif
    registeredIds_.erase(it);
}

void Win32HotkeyBackend::UnregisterAll() noexcept {
#ifdef _WIN32
    for (const auto& [_, hotkeyId] : registeredIds_) {
        (void)UnregisterHotKey(targetWindow_, hotkeyId);
    }
#endif
    registeredIds_.clear();
}

bool Win32HotkeyBackend::IsRegistered(EngineId targetEngine) const noexcept {
    return registeredIds_.contains(targetEngine);
}

}  // namespace probhat_feri::ime
