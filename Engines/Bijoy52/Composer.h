#pragma once

#include "BijoyConfig.h"
#include "KeyMapping.h"

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

namespace probhat_feri::bijoy {

// Independent Bijoy 52 Unicode composition engine.
// Verified against official "বিজয় নির্দেশিকা ২০২৫ সংস্করণ" (PDF pp. 4-5, 9, 11, 27).
// Does NOT reuse or share state with PROBHAT FERI.
class Composer {
public:
    explicit Composer(const BijoyConfig& config = BijoyConfig::CreateDefault());

    // Applies a resolved Bijoy key into the provided composition buffer and updates
    // internal link-key state (tracks 'g' link prefix cleanly).
    void ApplyKey(std::u16string& buffer, const BijoyResolvedKey& key);

    // Computes cluster-aware, surrogate-safe deletion length inside buffer.
    [[nodiscard]] std::size_t BackspaceDeleteLength(std::u16string_view text) const noexcept;

    // Deletes one logical unit from buffer and clears stale link-key state.
    void ApplyBackspace(std::u16string& buffer);

    [[nodiscard]] bool IsLinkPending() const noexcept { return linkPending_; }
    void ClearPendingState() noexcept { linkPending_ = false; }

private:
    static bool IsConsonantWithOptionalNuktaBefore(std::u16string_view text,
                                                   std::size_t exclusiveEnd,
                                                   std::size_t& outStart) noexcept;
    static std::size_t FindPrecedingClusterStart(std::u16string_view text,
                                                 std::size_t exclusiveEnd) noexcept;
    static bool DecodeCodePointBefore(std::u16string_view text,
                                      std::size_t exclusiveEnd,
                                      std::uint32_t& outCodePoint,
                                      std::size_t& outUnitCount) noexcept;

    void ApplyLinkKey(std::u16string& buffer);
    void ApplyReph(std::u16string& buffer);
    void ApplyPhala(std::u16string& buffer, char16_t phalaConsonant, bool allowZwjForRaYa);
    void ApplyText(std::u16string& buffer, std::u16string_view text, bool usedLinkLayer);

    BijoyConfig config_;
    bool linkPending_ = false;
};

}  // namespace probhat_feri::bijoy
