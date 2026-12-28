#pragma once

#include "CommonTypes.h"
#include "InputEvent.h"
#include "OutputEvent.h"

#include <string>

namespace probhat_feri {

enum class CompositionFlushMode : std::uint8_t {
    Commit = 0,
    Cancel = 1
};

struct EngineMetadata {
    EngineId id = EngineId::None;
    std::string englishName;
    std::u16string displayNameUtf16;
    std::string languageTag;          // e.g. "bn-BD", "en-US"
    EncodingType defaultEncoding = EncodingType::UnicodeUtf16;
    std::string version;
};

// Pure virtual contract implemented independently by each of the three engines:
// PROBHAT FERI, BIJOY 52, and ENGLISH.
// Engines must never share composition buffers or internal typing state.
class IEngine {
public:
    virtual ~IEngine() = default;

    [[nodiscard]] virtual EngineId GetId() const noexcept = 0;
    [[nodiscard]] virtual const EngineMetadata& GetMetadata() const noexcept = 0;
    [[nodiscard]] virtual EngineState GetState() const noexcept = 0;

    virtual Status Initialize() = 0;
    virtual Status Activate() = 0;
    virtual Status Deactivate() = 0;

    [[nodiscard]] virtual OutputEvent ProcessKey(const InputEvent& input) = 0;

    // Safely finalizes or cancels any unfinished composition when switching engines
    // or losing focus so no buffer leaks into another engine.
    [[nodiscard]] virtual OutputEvent FlushComposition(CompositionFlushMode mode) = 0;

    [[nodiscard]] virtual bool HasPendingComposition() const noexcept = 0;
    [[nodiscard]] virtual std::u16string GetPendingComposition() const = 0;

    virtual void ResetState() = 0;
};

}  // namespace probhat_feri
