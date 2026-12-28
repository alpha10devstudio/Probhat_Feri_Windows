#include "EnglishEngine.h"

namespace probhat_feri::english {

EnglishEngine::EnglishEngine(EnglishConfig config) : config_(std::move(config)) {
    metadata_.id = EngineId::English;
    metadata_.englishName = std::string(EngineIdToEnglishName(EngineId::English));
    metadata_.displayNameUtf16 = std::u16string(EngineIdToDisplayNameUtf16(EngineId::English));
    metadata_.languageTag = "en-US";
    metadata_.defaultEncoding = EncodingType::UnicodeUtf16;
    metadata_.version = "0.6.0";
}

EngineId EnglishEngine::GetId() const noexcept {
    return EngineId::English;
}

const EngineMetadata& EnglishEngine::GetMetadata() const noexcept {
    return metadata_;
}

EngineState EnglishEngine::GetState() const noexcept {
    return state_;
}

Status EnglishEngine::Initialize() {
    if (!config_.Validate()) {
        state_ = EngineState::Error;
        return Status::MakeError(StatusCode::InvalidArgument, "Invalid EnglishConfig");
    }
    state_ = EngineState::Initialized;
    return Status::Ok();
}

Status EnglishEngine::Activate() {
    if (state_ == EngineState::Uninitialized || state_ == EngineState::Error) {
        return Status::MakeError(StatusCode::NotInitialized, "EnglishEngine is not initialized");
    }
    state_ = EngineState::Active;
    return Status::Ok();
}

Status EnglishEngine::Deactivate() {
    if (state_ == EngineState::Uninitialized) {
        return Status::MakeError(StatusCode::NotInitialized, "EnglishEngine is not initialized");
    }
    state_ = EngineState::Inactive;
    return Status::Ok();
}

std::optional<char16_t> EnglishEngine::TranslateVirtualKey(
    std::uint32_t virtualKey,
    bool shiftPressed,
    bool capsLockOn,
    bool respectCapsLock) noexcept {
    // Letters A-Z: Shift XOR CapsLock (when CapsLock handling is enabled).
    if (virtualKey >= 'A' && virtualKey <= 'Z') {
        const bool upper = respectCapsLock ? (shiftPressed != capsLockOn) : shiftPressed;
        return static_cast<char16_t>(upper ? virtualKey : (virtualKey + 0x20u));
    }

    // Digits 0-9: Shift selects US-QWERTY symbols; CapsLock does not affect digits.
    if (virtualKey >= '0' && virtualKey <= '9') {
        if (!shiftPressed) {
            return static_cast<char16_t>(virtualKey);
        }
        static constexpr char16_t kShiftedDigits[10] = {
            u')', u'!', u'@', u'#', u'$', u'%', u'^', u'&', u'*', u'('
        };
        return kShiftedDigits[virtualKey - '0'];
    }

    if (virtualKey == kVkSpace) {
        return u' ';
    }

    // Standard US-QWERTY punctuation keys.
    switch (virtualKey) {
        case kVkOem1:
            return shiftPressed ? u':' : u';';
        case kVkOemPlus:
            return shiftPressed ? u'+' : u'=';
        case kVkOemComma:
            return shiftPressed ? u'<' : u',';
        case kVkOemMinus:
            return shiftPressed ? u'_' : u'-';
        case kVkOemPeriod:
            return shiftPressed ? u'>' : u'.';
        case kVkOem2:
            return shiftPressed ? u'?' : u'/';
        case kVkOem3:
            return shiftPressed ? u'~' : u'`';
        case kVkOem4:
            return shiftPressed ? u'{' : u'[';
        case kVkOem5:
            return shiftPressed ? u'|' : u'\\';
        case kVkOem6:
            return shiftPressed ? u'}' : u']';
        case kVkOem7:
            return shiftPressed ? u'"' : u'\'';
        default:
            return std::nullopt;
    }
}

OutputEvent EnglishEngine::ProcessKey(const InputEvent& input) {
    if (state_ != EngineState::Active || !input.IsKeyDown()) {
        return OutputEvent::PassThrough();
    }

    // Always respect system shortcuts, AltGr, and Meta combinations.
    if (input.IsCtrlPressed() || input.IsAltPressed() ||
        input.IsAltGrPressed() || HasModifier(input.modifiers, ModifierFlags::Meta)) {
        return OutputEvent::PassThrough();
    }

    // Native Windows pass-through mode lets OS/application handle input verbatim.
    if (config_.passThroughMode) {
        return OutputEvent::PassThrough();
    }

    // Explicit QWERTY commit mode: prefer OS unicodeHint only when none available
    // fallback to standard US-QWERTY translation table.
    if (input.unicodeHint >= 0x20u && input.unicodeHint != 0x7Fu) {
        return OutputEvent::Commit(std::u16string(1, input.unicodeHint), EncodingType::UnicodeUtf16);
    }

    const auto translated = TranslateVirtualKey(
        input.virtualKey,
        input.IsShiftPressed(),
        input.IsCapsLockOn(),
        config_.respectCapsLock);

    if (!translated.has_value()) {
        return OutputEvent::PassThrough();
    }

    return OutputEvent::Commit(std::u16string(1, *translated), EncodingType::UnicodeUtf16);
}

OutputEvent EnglishEngine::FlushComposition(CompositionFlushMode) {
    return OutputEvent::PassThrough();
}

bool EnglishEngine::HasPendingComposition() const noexcept {
    return false;
}

std::u16string EnglishEngine::GetPendingComposition() const {
    return {};
}

void EnglishEngine::ResetState() {
    // EnglishEngine is stateless with respect to text composition.
}

const EnglishConfig& EnglishEngine::GetConfig() const noexcept {
    return config_;
}

}  // namespace probhat_feri::english
