#pragma once

#include "Composer.h"
#include "EngineInterface.h"
#include "ProvatConfig.h"

#include <string>

namespace probhat_feri::provat {

// Independent PROBHAT FERI Bengali Unicode input engine (Engine 01).
// Owns its private composition buffer and never shares state with BIJOY 52 or ENGLISH.
class ProvatEngine final : public IEngine {
public:
    explicit ProvatEngine(ProvatConfig config = ProvatConfig::CreateDefault());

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

    [[nodiscard]] const ProvatConfig& GetConfig() const noexcept;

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

    ProvatConfig config_;
    Composer composer_;
    EngineMetadata metadata_{};
    EngineState state_ = EngineState::Uninitialized;
    std::u16string compositionBuffer_;
};

}  // namespace probhat_feri::provat
