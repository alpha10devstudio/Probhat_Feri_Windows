#include "ProvatEngine.h"

#include "KeyMapping.h"

#include <utility>

namespace probhat_feri::provat {

ProvatEngine::ProvatEngine(ProvatConfig config)
    : config_(std::move(config)), composer_(config_) {
    metadata_.id = EngineId::ProvatFeri;
    metadata_.englishName = std::string(EngineIdToEnglishName(EngineId::ProvatFeri));
    metadata_.displayNameUtf16 = std::u16string(EngineIdToDisplayNameUtf16(EngineId::ProvatFeri));
    metadata_.languageTag = "bn-BD";
    metadata_.defaultEncoding = EncodingType::UnicodeUtf16;
    metadata_.version = "0.4.0";
}

EngineId ProvatEngine::GetId() const noexcept {
    return metadata_.id;
}

const EngineMetadata& ProvatEngine::GetMetadata() const noexcept {
    return metadata_;
}

EngineState ProvatEngine::GetState() const noexcept {
    return state_;
}

Status ProvatEngine::Initialize() {
    if (!config_.Validate()) {
        state_ = EngineState::Error;
        return Status::MakeError(
            StatusCode::InvalidArgument, "Invalid PROBHAT FERI engine configuration.");
    }
    compositionBuffer_.clear();
    state_ = EngineState::Initialized;
    return Status::Ok();
}

Status ProvatEngine::Activate() {
    if (state_ == EngineState::Uninitialized) {
        return Status::MakeError(
            StatusCode::NotInitialized, "PROBHAT FERI engine must be initialized before activation.");
    }
    if (state_ == EngineState::Error) {
        return Status::MakeError(
            StatusCode::InternalError, "PROBHAT FERI engine is in an error state.");
    }
    compositionBuffer_.clear();
    state_ = EngineState::Active;
    return Status::Ok();
}

Status ProvatEngine::Deactivate() {
    compositionBuffer_.clear();
    if (state_ != EngineState::Uninitialized && state_ != EngineState::Error) {
        state_ = EngineState::Inactive;
    }
    return Status::Ok();
}

bool ProvatEngine::IsBoundaryNavigationKey(std::uint32_t virtualKey) noexcept {
    return virtualKey == kVkReturn ||
           virtualKey == kVkTab ||
           (virtualKey >= kVkEnd && virtualKey <= kVkDown);
}

OutputEvent ProvatEngine::ProcessKey(const InputEvent& input) {
    if (state_ != EngineState::Active || !input.IsKeyDown()) {
        return OutputEvent::PassThrough();
    }

    // Preserve OS/application shortcut combinations (Ctrl/Alt/Meta/AltGr).
    if (input.IsCtrlPressed() || input.IsAltPressed() || input.IsAltGrPressed() ||
        HasModifier(input.modifiers, ModifierFlags::Meta)) {
        return OutputEvent::PassThrough();
    }

    // Hasanta/ZWJ-aware Backspace inside active composition buffer.
    if (input.virtualKey == kVkBack) {
        if (compositionBuffer_.empty()) {
            return OutputEvent::PassThrough();
        }
        const std::size_t deleteCount = composer_.BackspaceDeleteLength(compositionBuffer_);
        if (deleteCount >= compositionBuffer_.size()) {
            compositionBuffer_.clear();
            return OutputEvent::CancelCompositionEvent();
        }
        compositionBuffer_.erase(compositionBuffer_.size() - deleteCount, deleteCount);
        return OutputEvent::Composition(
            compositionBuffer_, compositionBuffer_.size(), EncodingType::UnicodeUtf16);
    }

    // Escape cancels unfinished composition without committing.
    if (input.virtualKey == kVkEscape) {
        if (compositionBuffer_.empty()) {
            return OutputEvent::PassThrough();
        }
        compositionBuffer_.clear();
        return OutputEvent::CancelCompositionEvent();
    }

    // Space commits the current word together with a space character.
    if (input.virtualKey == kVkSpace) {
        if (compositionBuffer_.empty()) {
            return OutputEvent::PassThrough();
        }
        std::u16string committed = std::move(compositionBuffer_);
        compositionBuffer_.clear();
        committed.push_back(u' ');
        OutputEvent event = OutputEvent::Commit(std::move(committed), EncodingType::UnicodeUtf16);
        event.action = OutputAction::CommitAndClearComposition;
        return event;
    }

    // Enter, Tab, and caret navigation commit any pending composition first.
    if (IsBoundaryNavigationKey(input.virtualKey)) {
        if (compositionBuffer_.empty()) {
            return OutputEvent::PassThrough();
        }
        std::u16string committed = std::move(compositionBuffer_);
        compositionBuffer_.clear();
        OutputEvent event = OutputEvent::Commit(std::move(committed), EncodingType::UnicodeUtf16);
        event.action = OutputAction::CommitAndClearComposition;
        return event;
    }

    // Match Android physical key behavior: Shift accesses the secondary Bengali layer.
    const auto mapped = KeyMapping::MapVirtualKey(
        input.virtualKey, input.IsShiftPressed(), config_.useBengaliDigits);
    if (!mapped.has_value()) {
        // Unmapped keys (including Android-unverified punctuation/shifted digits)
        // pass through untouched rather than inventing mappings.
        return OutputEvent::PassThrough();
    }

    const ComposeResult composed = composer_.ComposeBengaliInput(compositionBuffer_, *mapped);
    const std::size_t safeDelete =
        composed.deleteBefore > compositionBuffer_.size()
            ? compositionBuffer_.size()
            : composed.deleteBefore;
    if (safeDelete > 0) {
        compositionBuffer_.erase(compositionBuffer_.size() - safeDelete, safeDelete);
    }
    compositionBuffer_.append(composed.commitText);

    return OutputEvent::Composition(
        compositionBuffer_, compositionBuffer_.size(), EncodingType::UnicodeUtf16);
}

OutputEvent ProvatEngine::FlushComposition(CompositionFlushMode mode) {
    if (compositionBuffer_.empty()) {
        return OutputEvent::PassThrough();
    }

    std::u16string buffer = std::move(compositionBuffer_);
    compositionBuffer_.clear();

    if (mode == CompositionFlushMode::Cancel) {
        return OutputEvent::CancelCompositionEvent();
    }

    OutputEvent event = OutputEvent::Commit(std::move(buffer), EncodingType::UnicodeUtf16);
    event.action = OutputAction::CommitAndClearComposition;
    return event;
}

bool ProvatEngine::HasPendingComposition() const noexcept {
    return !compositionBuffer_.empty();
}

std::u16string ProvatEngine::GetPendingComposition() const {
    return compositionBuffer_;
}

void ProvatEngine::ResetState() {
    compositionBuffer_.clear();
}

const ProvatConfig& ProvatEngine::GetConfig() const noexcept {
    return config_;
}

}  // namespace probhat_feri::provat
