#include "HotkeyManager.h"

#include <utility>

namespace probhat_feri {

HotkeyManager::HotkeyManager(IHotkeyBackend* backend) : backend_(backend) {}

void HotkeyManager::SetBackend(IHotkeyBackend* backend) noexcept {
    backend_ = backend;
}

std::vector<HotkeyBinding> HotkeyManager::GetDefaultBindings() {
    const ModifierFlags defaultMods = ModifierFlags::Ctrl | ModifierFlags::Alt;
    return {
        HotkeyBinding{EngineId::ProvatFeri, defaultMods, kVirtualKeyP, "Ctrl + Alt + P"},
        HotkeyBinding{EngineId::Bijoy52, defaultMods, kVirtualKeyB, "Ctrl + Alt + B"},
        HotkeyBinding{EngineId::English, defaultMods, kVirtualKeyE, "Ctrl + Alt + E"},
    };
}

HotkeyBinding HotkeyManager::GetDefaultBinding(EngineId targetEngine) {
    for (const auto& binding : GetDefaultBindings()) {
        if (binding.targetEngine == targetEngine) {
            return binding;
        }
    }
    return HotkeyBinding{};
}

Status HotkeyManager::RegisterDefaultBindings() {
    const auto defaults = GetDefaultBindings();
    for (const auto& binding : defaults) {
        const Status status = RegisterBinding(binding);
        if (!status.IsOk()) {
            return status;
        }
    }
    return Status::Ok();
}

Status HotkeyManager::ResetToDefaultBindings() {
    const std::vector<HotkeyBinding> previous = GetAllBindings();
    Clear();
    const Status status = RegisterDefaultBindings();
    if (!status.IsOk()) {
        Clear();
        for (const auto& binding : previous) {
            (void)RegisterBinding(binding);
        }
    }
    return status;
}

Status HotkeyManager::RegisterBinding(const HotkeyBinding& binding) {
    if (!binding.IsValid()) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Hotkey binding requires a valid engine and virtual key.");
    }

    if (bindings_.contains(binding.targetEngine)) {
        return Status::MakeError(
            StatusCode::Conflict,
            "Duplicate hotkey registration for engine: " +
                std::string(EngineIdToEnglishName(binding.targetEngine)));
    }

    for (const auto& [existingEngine, existingBinding] : bindings_) {
        if (SameChord(existingBinding, binding)) {
            return Status::MakeError(
                StatusCode::Conflict,
                "Hotkey '" + binding.displayText + "' is already assigned to " +
                    std::string(EngineIdToEnglishName(existingEngine)) + ".");
        }
    }

    // Do not silently remap or override occupied OS shortcuts.
    if (backend_ != nullptr) {
        const Status backendStatus = backend_->RegisterSystemHotkey(binding);
        if (!backendStatus.IsOk()) {
            return backendStatus;
        }
    }

    bindings_.emplace(binding.targetEngine, binding);
    return Status::Ok();
}

Status HotkeyManager::RebindHotkey(const HotkeyBinding& newBinding) {
    if (!newBinding.IsValid()) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Hotkey binding requires a valid engine and virtual key.");
    }

    for (const auto& [existingEngine, existingBinding] : bindings_) {
        if (existingEngine != newBinding.targetEngine && SameChord(existingBinding, newBinding)) {
            return Status::MakeError(
                StatusCode::Conflict,
                "Hotkey '" + newBinding.displayText + "' is already assigned to " +
                    std::string(EngineIdToEnglishName(existingEngine)) + ".");
        }
    }

    const auto existingIt = bindings_.find(newBinding.targetEngine);
    if (existingIt != bindings_.end() && SameChord(existingIt->second, newBinding)) {
        existingIt->second.displayText = newBinding.displayText;
        return Status::Ok();
    }

    // Unregister previous binding for this engine before registering the replacement,
    // and roll back cleanly if the new OS shortcut is occupied or fails.
    if (backend_ != nullptr) {
        const bool hadPrevious = (existingIt != bindings_.end());
        HotkeyBinding previousBinding{};
        if (hadPrevious) {
            previousBinding = existingIt->second;
            backend_->UnregisterSystemHotkey(newBinding.targetEngine);
        }

        const Status backendStatus = backend_->RegisterSystemHotkey(newBinding);
        if (!backendStatus.IsOk()) {
            if (hadPrevious) {
                (void)backend_->RegisterSystemHotkey(previousBinding);
            }
            return backendStatus;
        }
    }

    bindings_[newBinding.targetEngine] = newBinding;
    return Status::Ok();
}

Status HotkeyManager::UnregisterBinding(EngineId targetEngine) {
    const auto it = bindings_.find(targetEngine);
    if (it == bindings_.end()) {
        return Status::MakeError(
            StatusCode::NotFound,
            "No hotkey binding registered for engine: " +
                std::string(EngineIdToEnglishName(targetEngine)));
    }

    if (backend_ != nullptr) {
        backend_->UnregisterSystemHotkey(targetEngine);
    }

    bindings_.erase(it);
    return Status::Ok();
}

void HotkeyManager::Clear() {
    if (backend_ != nullptr) {
        for (const auto& [engineId, _] : bindings_) {
            backend_->UnregisterSystemHotkey(engineId);
        }
    }
    bindings_.clear();
}

bool HotkeyManager::HasBinding(EngineId targetEngine) const noexcept {
    return bindings_.contains(targetEngine);
}

const HotkeyBinding* HotkeyManager::GetBinding(EngineId targetEngine) const noexcept {
    const auto it = bindings_.find(targetEngine);
    return (it != bindings_.end()) ? &it->second : nullptr;
}

std::vector<HotkeyBinding> HotkeyManager::GetAllBindings() const {
    std::vector<HotkeyBinding> list;
    list.reserve(bindings_.size());
    for (const auto& [_, binding] : bindings_) {
        list.push_back(binding);
    }
    return list;
}

EngineId HotkeyManager::MatchHotkey(const InputEvent& input) const noexcept {
    if (!input.IsKeyDown() || input.isRepeat) {
        return EngineId::None;
    }

    // Respect AltGr on international keyboard layouts so AltGr characters are
    // never misclassified as Ctrl + Alt engine-switching shortcuts.
    if (input.IsAltGrPressed()) {
        return EngineId::None;
    }

    const ModifierFlags chordMods = NormalizeChordModifiers(input.modifiers);

    for (const auto& [engineId, binding] : bindings_) {
        if (binding.virtualKey == input.virtualKey &&
            NormalizeChordModifiers(binding.modifiers) == chordMods) {
            return engineId;
        }
    }

    return EngineId::None;
}

ModifierFlags HotkeyManager::NormalizeChordModifiers(ModifierFlags flags) noexcept {
    constexpr ModifierFlags kChordMask =
        ModifierFlags::Shift | ModifierFlags::Ctrl | ModifierFlags::Alt | ModifierFlags::Meta;
    return flags & kChordMask;
}

bool HotkeyManager::SameChord(const HotkeyBinding& a, const HotkeyBinding& b) noexcept {
    return a.virtualKey == b.virtualKey &&
           NormalizeChordModifiers(a.modifiers) == NormalizeChordModifiers(b.modifiers);
}

}  // namespace probhat_feri
