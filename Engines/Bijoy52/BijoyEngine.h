#pragma once

#include "BijoyConfig.h"
#include "Composer.h"
#include "EncodingConverter.h"
#include "EngineInterface.h"

#include <string>

namespace probhat_feri::bijoy {

// Independent BIJOY 52 input engine (Engine 02).
// Owns its private composition buffer, link-key state, and encoding converter.
// Never shares state or rules with PROBHAT FERI or ENGLISH.
class BijoyEngine final : public IEngine {
public:
    explicit BijoyEngine(BijoyConfig config = BijoyConfig::CreateDefault());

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

    [[nodiscard]] const BijoyConfig& GetConfig() const noexcept;
    [[nodiscard]] EncodingConverter& GetEncodingConverter() noexcept;
    [[nodiscard]] const EncodingConverter& GetEncodingConverter() const noexcept;

private:
    static constexpr std::uint32_t kVkBack = 0x08u;
    static constexpr std::uint32_t kVkTab = 0x09u;
    static constexpr std::uint32_t kVkReturn = 0x0Du;
    static constexpr std::uint32_t kVkEscape = 0x1Bu;
    static constexpr std::uint32_t kVkSpace = 0x20u;
    static constexpr std::uint32_t kVkEnd = 0x23u;
    static constexpr std::uint32_t kVkHome = 0x24u;
    static constexpr std::uint32_t kVkLeft = 0x25u;
    static constexpr std::uint32_t kVkUp = 0x26u;
    static constexpr std::uint32_t kVkRight = 0x27u;
    static constexpr std::uint32_t kVkDown = 0x28u;

    static bool IsBoundaryNavigationKey(std::uint32_t virtualKey) noexcept;
    [[nodiscard]] OutputEvent BuildCommitAndClear(std::u16string text);

    BijoyConfig config_;
    Composer composer_;
    EncodingConverter encodingConverter_;
    EngineMetadata metadata_{};
    EngineState state_ = EngineState::Uninitialized;
    std::u16string compositionBuffer_;
};

}  // namespace probhat_feri::bijoy
