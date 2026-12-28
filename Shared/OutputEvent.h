#pragma once

#include "CommonTypes.h"

#include <cstddef>
#include <string>

namespace probhat_feri {

enum class OutputAction : std::uint8_t {
    PassThrough = 0,                // Forward key untouched to target application
    ConsumeOnly = 1,                // Swallow key without emitting text changes
    CommitText = 2,                 // Commit final text into document
    UpdateComposition = 3,          // Update active TSF composition text
    CommitAndClearComposition = 4,  // Finalize current composition and clear buffer
    CancelComposition = 5,          // Cancel active composition without committing
    ReplaceBeforeCaret = 6,         // Replace N UTF-16 code units before caret
    SwitchEngineRequest = 7         // Request Main Controller to switch engines
};

// Normalized instruction returned by an engine or controller to the Windows TSF layer.
struct OutputEvent {
    bool consumed = false;
    OutputAction action = OutputAction::PassThrough;
    std::u16string commitText;
    std::u16string compositionText;
    std::size_t caretPosition = 0;          // Relative to compositionText in UTF-16 units
    std::size_t deleteBeforeCaret = 0;      // Used with ReplaceBeforeCaret
    TextRange selectionRange{};
    EngineId requestedEngine = EngineId::None;
    EncodingType outputEncoding = EncodingType::UnicodeUtf16;
    Status status = Status::Ok();

    [[nodiscard]] static OutputEvent PassThrough() {
        return OutputEvent{};
    }

    [[nodiscard]] static OutputEvent Consume() {
        OutputEvent event;
        event.consumed = true;
        event.action = OutputAction::ConsumeOnly;
        return event;
    }

    [[nodiscard]] static OutputEvent Commit(std::u16string text,
                                            EncodingType encoding = EncodingType::UnicodeUtf16) {
        OutputEvent event;
        event.consumed = true;
        event.action = OutputAction::CommitText;
        event.commitText = std::move(text);
        event.outputEncoding = encoding;
        return event;
    }

    [[nodiscard]] static OutputEvent Composition(std::u16string text,
                                                 std::size_t caret,
                                                 EncodingType encoding = EncodingType::UnicodeUtf16) {
        OutputEvent event;
        event.consumed = true;
        event.action = OutputAction::UpdateComposition;
        event.compositionText = std::move(text);
        event.caretPosition = caret;
        event.outputEncoding = encoding;
        return event;
    }

    [[nodiscard]] static OutputEvent CancelCompositionEvent() {
        OutputEvent event;
        event.consumed = true;
        event.action = OutputAction::CancelComposition;
        return event;
    }
};

}  // namespace probhat_feri
