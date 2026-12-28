#pragma once

#include "CommonTypes.h"
#include "InputEvent.h"

#include <cstdint>
#include <map>
#include <vector>

namespace probhat_feri {

// Optional OS integration backend (e.g., Windows RegisterHotKey / TSF binding
// implemented in Phase 07). Pure C++ matching remains testable on all platforms.
class IHotkeyBackend {
public:
    virtual ~IHotkeyBackend() = default;

    [[nodiscard]] virtual Status RegisterSystemHotkey(const HotkeyBinding& binding) = 0;
    virtual void UnregisterSystemHotkey(EngineId targetEngine) = 0;
};

// Manages engine-switching hotkeys with conflict detection, duplicate prevention,
// AltGr awareness, and non-silent failure reporting.
class HotkeyManager {
public:
    static constexpr std::uint32_t kVirtualKeyP = 0x50u;
    static constexpr std::uint32_t kVirtualKeyB = 0x42u;
    static constexpr std::uint32_t kVirtualKeyE = 0x45u;

    explicit HotkeyManager(IHotkeyBackend* backend = nullptr);

    void SetBackend(IHotkeyBackend* backend) noexcept;

    [[nodiscard]] static std::vector<HotkeyBinding> GetDefaultBindings();
    [[nodiscard]] static HotkeyBinding GetDefaultBinding(EngineId targetEngine);
    Status RegisterDefaultBindings();
    Status ResetToDefaultBindings();

    Status RegisterBinding(const HotkeyBinding& binding);
    Status RebindHotkey(const HotkeyBinding& newBinding);
    Status UnregisterBinding(EngineId targetEngine);
    void Clear();

    [[nodiscard]] bool HasBinding(EngineId targetEngine) const noexcept;
    [[nodiscard]] const HotkeyBinding* GetBinding(EngineId targetEngine) const noexcept;
    [[nodiscard]] std::vector<HotkeyBinding> GetAllBindings() const;

    // Returns the matching target engine on a non-repeating KeyDown chord,
    // or EngineId::None when no shortcut matches (or when AltGr is active).
    [[nodiscard]] EngineId MatchHotkey(const InputEvent& input) const noexcept;

    [[nodiscard]] static ModifierFlags NormalizeChordModifiers(ModifierFlags flags) noexcept;
    [[nodiscard]] static bool SameChord(const HotkeyBinding& a, const HotkeyBinding& b) noexcept;

private:
    IHotkeyBackend* backend_ = nullptr;
    std::map<EngineId, HotkeyBinding> bindings_;
};

}  // namespace probhat_feri
