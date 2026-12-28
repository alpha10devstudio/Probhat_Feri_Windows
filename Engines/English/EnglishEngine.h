#pragma once

#include "EngineInterface.h"
#include "EnglishConfig.h"

#include <cstdint>
#include <optional>
#include <string>

namespace probhat_feri::english {

// Independent ENGLISH standard QWERTY input engine (Engine 03).
// Never uses Bengali composition buffers or shares state with PROBHAT FERI or BIJOY 52.
class EnglishEngine final : public IEngine {
public:
    explicit EnglishEngine(EnglishConfig config = EnglishConfig::CreateDefault());

    [[nodiscard]] EngineId GetId() const noexcept override;
    [[nodiscard]] const EngineMetadata& GetMetadata() const noexcept override;
    [[nodiscard]] EngineState GetState() const noexcept override;

    Status Initialize() override;
    Status Activate() override;
    Status Deactivate() override;

    [[nodiscard]] OutputEvent ProcessKey(const InputEvent& input) override;
    [[nodiscard]] OutputEvent FlushComposition(CompositionFlushMode mode) override;

    [[nodiscard]] bool HasPendingComposition() const noexcept override;
    [[nodiscard]] std::u16string GetPendingComposition() const override;

    void ResetState() override;

    [[nodiscard]] const EnglishConfig& GetConfig() const noexcept;

    // Pure helper translating a standard US-QWERTY Windows virtual key code
    // to its printable UTF-16 character. CapsLock affects A-Z only (Shift XOR CapsLock);
    // digits and punctuation respond to Shift only — matching standard Windows behavior.
    [[nodiscard]] static std::optional<char16_t> TranslateVirtualKey(
        std::uint32_t virtualKey,
        bool shiftPressed,
        bool capsLockOn,
        bool respectCapsLock = true) noexcept;

private:
    static constexpr std::uint32_t kVkSpace = 0x20u;
    static constexpr std::uint32_t kVkOem1 = 0xBAu;       // ; :
    static constexpr std::uint32_t kVkOemPlus = 0xBBu;    // = +
    static constexpr std::uint32_t kVkOemComma = 0xBCu;   // , <
    static constexpr std::uint32_t kVkOemMinus = 0xBDu;   // - _
    static constexpr std::uint32_t kVkOemPeriod = 0xBEu;  // . >
    static constexpr std::uint32_t kVkOem2 = 0xBFu;       // / ?
    static constexpr std::uint32_t kVkOem3 = 0xC0u;       // ` ~
    static constexpr std::uint32_t kVkOem4 = 0xDBu;       // [ {
    static constexpr std::uint32_t kVkOem5 = 0xDCu;       // \ |
    static constexpr std::uint32_t kVkOem6 = 0xDDu;       // ] }
    static constexpr std::uint32_t kVkOem7 = 0xDEu;       // ' "

    EnglishConfig config_;
    EngineMetadata metadata_{};
    EngineState state_ = EngineState::Uninitialized;
};

}  // namespace probhat_feri::english
