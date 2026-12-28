#include "BijoyEngine.h"

#include "KeyMapping.h"

namespace probhat_feri::bijoy {

BijoyEngine::BijoyEngine(BijoyConfig config)
    : config_(std::move(config)), composer_(config_) {
    metadata_.id = EngineId::Bijoy52;
    metadata_.englishName = std::string(EngineIdToEnglishName(EngineId::Bijoy52));
    metadata_.displayNameUtf16 = std::u16string(EngineIdToDisplayNameUtf16(EngineId::Bijoy52));
    metadata_.languageTag = "bn-BD";
    metadata_.defaultEncoding = (config_.outputMode == BijoyOutputMode::ClassicAnsi)
                                    ? EncodingType::BijoyLegacyAnsi
                                    : EncodingType::UnicodeUtf16;
    metadata_.version = "0.5.0";
}

EngineId BijoyEngine::GetId() const noexcept {
    return EngineId::Bijoy52;
}

const EngineMetadata& BijoyEngine::GetMetadata() const noexcept {
    return metadata_;
}

EngineState BijoyEngine::GetState() const noexcept {
    return state_;
}

Status BijoyEngine::Initialize() {
    if (!config_.Validate()) {
        state_ = EngineState::Error;
        return Status::MakeError(StatusCode::InvalidArgument, "Invalid BijoyConfig");
    }
    ResetState();
    state_ = EngineState::Initialized;
    return Status::Ok();
}

Status BijoyEngine::Activate() {
    if (state_ == EngineState::Uninitialized || state_ == EngineState::Error) {
        return Status::MakeError(StatusCode::NotInitialized, "BijoyEngine is not initialized");
    }
    state_ = EngineState::Active;
    return Status::Ok();
}

Status BijoyEngine::Deactivate() {
    if (state_ == EngineState::Uninitialized) {
        return Status::MakeError(StatusCode::NotInitialized, "BijoyEngine is not initialized");
    }
    state_ = EngineState::Inactive;
    return Status::Ok();
}

bool BijoyEngine::IsBoundaryNavigationKey(std::uint32_t virtualKey) noexcept {
    return virtualKey == kVkReturn || virtualKey == kVkTab ||
           (virtualKey >= kVkEnd && virtualKey <= kVkDown);
}

OutputEvent BijoyEngine::BuildCommitAndClear(std::u16string text) {
    OutputEvent event;
    event.consumed = true;
    event.action = OutputAction::CommitAndClearComposition;
    event.outputEncoding = metadata_.defaultEncoding;

    if (config_.outputMode == BijoyOutputMode::ClassicAnsi && !text.empty()) {
        const EncodingConversionResult conv = encodingConverter_.ConvertFromUnicode(text);
        if (!conv.IsOk()) {
            event.status = conv.status;
            event.commitText.clear();
        } else {
            event.commitText.reserve(conv.legacyBytes.size());
            for (std::uint8_t byte : conv.legacyBytes) {
                event.commitText.push_back(static_cast<char16_t>(byte));
            }
        }
    } else {
        event.commitText = std::move(text);
    }

    compositionBuffer_.clear();
    composer_.ClearPendingState();
    return event;
}

OutputEvent BijoyEngine::ProcessKey(const InputEvent& input) {
    if (state_ != EngineState::Active || !input.IsKeyDown()) {
        return OutputEvent::PassThrough();
    }

    // Respect system shortcuts and AltGr international combinations.
    if (input.IsCtrlPressed() || input.IsAltPressed() ||
        input.IsAltGrPressed() || HasModifier(input.modifiers, ModifierFlags::Meta)) {
        return OutputEvent::PassThrough();
    }

    const std::uint32_t vk = input.virtualKey;

    if (vk == kVkBack) {
        if (compositionBuffer_.empty()) {
            return OutputEvent::PassThrough();
        }
        composer_.ApplyBackspace(compositionBuffer_);
        if (compositionBuffer_.empty()) {
            return OutputEvent::CancelCompositionEvent();
        }
        return OutputEvent::Composition(
            compositionBuffer_, compositionBuffer_.size(), metadata_.defaultEncoding);
    }

    if (vk == kVkEscape) {
        if (compositionBuffer_.empty()) {
            return OutputEvent::PassThrough();
        }
        ResetState();
        return OutputEvent::CancelCompositionEvent();
    }

    if (vk == kVkSpace) {
        if (compositionBuffer_.empty()) {
            return OutputEvent::PassThrough();
        }
        std::u16string committed = std::move(compositionBuffer_);
        committed.push_back(u' ');
        return BuildCommitAndClear(std::move(committed));
    }

    if (IsBoundaryNavigationKey(vk)) {
        if (compositionBuffer_.empty()) {
            return OutputEvent::PassThrough();
        }
        std::u16string committed = std::move(compositionBuffer_);
        return BuildCommitAndClear(std::move(committed));
    }

    // CapsLock does not invert Shift layer for Bengali input.
    const bool shifted = input.IsShiftPressed();
    const auto resolved = KeyMapping::ResolveVirtualKey(
        vk, shifted, composer_.IsLinkPending(),
        config_.useBengaliDigits, config_.enableLinkKeyVowels);

    if (!resolved.has_value()) {
        if (!compositionBuffer_.empty()) {
            // Safely commit pending Bengali text before passing through an unmapped key.
            std::u16string committed = std::move(compositionBuffer_);
            return BuildCommitAndClear(std::move(committed));
        }
        return OutputEvent::PassThrough();
    }

    composer_.ApplyKey(compositionBuffer_, *resolved);

    return OutputEvent::Composition(
        compositionBuffer_, compositionBuffer_.size(), metadata_.defaultEncoding);
}

OutputEvent BijoyEngine::FlushComposition(CompositionFlushMode mode) {
    if (compositionBuffer_.empty()) {
        composer_.ClearPendingState();
        return OutputEvent::PassThrough();
    }

    if (mode == CompositionFlushMode::Cancel) {
        ResetState();
        return OutputEvent::CancelCompositionEvent();
    }

    std::u16string committed = std::move(compositionBuffer_);
    return BuildCommitAndClear(std::move(committed));
}

bool BijoyEngine::HasPendingComposition() const noexcept {
    return !compositionBuffer_.empty();
}

std::u16string BijoyEngine::GetPendingComposition() const {
    return compositionBuffer_;
}

void BijoyEngine::ResetState() {
    compositionBuffer_.clear();
    composer_.ClearPendingState();
}

const BijoyConfig& BijoyEngine::GetConfig() const noexcept {
    return config_;
}

EncodingConverter& BijoyEngine::GetEncodingConverter() noexcept {
    return encodingConverter_;
}

const EncodingConverter& BijoyEngine::GetEncodingConverter() const noexcept {
    return encodingConverter_;
}

}  // namespace probhat_feri::bijoy
