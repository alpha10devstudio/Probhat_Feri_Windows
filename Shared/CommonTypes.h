#pragma once

#include <cstdint>
#include <string>
#include <string_view>

namespace probhat_feri {

enum class EngineId : std::uint8_t {
    None = 0,
    ProvatFeri = 1,
    Bijoy52 = 2,
    English = 3
};

enum class EngineState : std::uint8_t {
    Uninitialized = 0,
    Initialized = 1,
    Active = 2,
    Inactive = 3,
    Error = 4
};

enum class EncodingType : std::uint8_t {
    Unknown = 0,
    UnicodeUtf16 = 1,
    BijoyLegacyAnsi = 2
};

enum class StatusCode : std::uint16_t {
    Ok = 0,
    InvalidArgument = 1,
    NotInitialized = 2,
    AlreadyInitialized = 3,
    AlreadyActive = 4,
    NotFound = 5,
    Conflict = 6,
    Unsupported = 7,
    EncodingError = 8,
    InternalError = 9
};

struct Status {
    StatusCode code = StatusCode::Ok;
    std::string message;

    [[nodiscard]] constexpr bool IsOk() const noexcept {
        return code == StatusCode::Ok;
    }

    [[nodiscard]] static Status Ok() {
        return Status{StatusCode::Ok, {}};
    }

    [[nodiscard]] static Status MakeError(StatusCode errorCode, std::string errorMessage) {
        return Status{errorCode, std::move(errorMessage)};
    }
};

enum class ModifierFlags : std::uint32_t {
    None     = 0,
    Shift    = 1u << 0,
    Ctrl     = 1u << 1,
    Alt      = 1u << 2,
    Meta     = 1u << 3,
    AltGr    = 1u << 4,
    CapsLock = 1u << 5,
    NumLock  = 1u << 6
};

[[nodiscard]] constexpr ModifierFlags operator|(ModifierFlags lhs, ModifierFlags rhs) noexcept {
    return static_cast<ModifierFlags>(
        static_cast<std::uint32_t>(lhs) | static_cast<std::uint32_t>(rhs));
}

[[nodiscard]] constexpr ModifierFlags operator&(ModifierFlags lhs, ModifierFlags rhs) noexcept {
    return static_cast<ModifierFlags>(
        static_cast<std::uint32_t>(lhs) & static_cast<std::uint32_t>(rhs));
}

constexpr ModifierFlags& operator|=(ModifierFlags& lhs, ModifierFlags rhs) noexcept {
    lhs = lhs | rhs;
    return lhs;
}

[[nodiscard]] constexpr bool HasModifier(ModifierFlags value, ModifierFlags flag) noexcept {
    return (static_cast<std::uint32_t>(value) & static_cast<std::uint32_t>(flag)) != 0u;
}

struct TextRange {
    std::size_t start = 0;
    std::size_t length = 0;

    [[nodiscard]] constexpr bool IsEmpty() const noexcept {
        return length == 0;
    }

    [[nodiscard]] constexpr bool operator==(const TextRange& other) const noexcept = default;
};

struct HotkeyBinding {
    EngineId targetEngine = EngineId::None;
    ModifierFlags modifiers = ModifierFlags::None;
    std::uint32_t virtualKey = 0;
    std::string displayText;

    [[nodiscard]] constexpr bool IsValid() const noexcept {
        return targetEngine != EngineId::None && virtualKey != 0;
    }
};

[[nodiscard]] constexpr std::string_view EngineIdToKey(EngineId id) noexcept {
    switch (id) {
        case EngineId::ProvatFeri:
            return "provat_feri";
        case EngineId::Bijoy52:
            return "bijoy_52";
        case EngineId::English:
            return "english";
        case EngineId::None:
        default:
            return "none";
    }
}

[[nodiscard]] constexpr std::string_view EngineIdToEnglishName(EngineId id) noexcept {
    switch (id) {
        case EngineId::ProvatFeri:
            return "PROBHAT FERI";
        case EngineId::Bijoy52:
            return "BIJOY 52";
        case EngineId::English:
            return "English";
        case EngineId::None:
        default:
            return "None";
    }
}

[[nodiscard]] constexpr std::u16string_view EngineIdToDisplayNameUtf16(EngineId id) noexcept {
    switch (id) {
        case EngineId::ProvatFeri:
            return u"প্রভাতফেরী";
        case EngineId::Bijoy52:
            return u"বিজয় ৫২";
        case EngineId::English:
            return u"English";
        case EngineId::None:
        default:
            return u"";
    }
}

}  // namespace probhat_feri
