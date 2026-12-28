#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <windows.h>
#include <msctf.h>
#endif

namespace probhat_feri::ime {

// OS-independent composition state snapshot so composition invariants can be
// verified on both Linux and Windows without TSF COM objects.
class CompositionState {
public:
    void Set(std::u16string_view text, std::size_t caret);
    std::u16string Commit();
    void Cancel() noexcept;
    void Clear() noexcept;

    [[nodiscard]] bool IsActive() const noexcept;
    [[nodiscard]] const std::u16string& GetText() const noexcept;
    [[nodiscard]] std::size_t GetCaret() const noexcept;

private:
    bool active_ = false;
    std::u16string text_;
    std::size_t caret_ = 0;
};

#ifdef _WIN32

// Owns the active TSF ITfComposition object and mirrors its text/caret state.
// All document operations must execute inside a valid TfEditCookie.
class CompositionManager {
public:
    CompositionManager() = default;
    ~CompositionManager();

    CompositionManager(const CompositionManager&) = delete;
    CompositionManager& operator=(const CompositionManager&) = delete;

    HRESULT StartOrUpdate(ITfContext* context,
                          TfEditCookie editCookie,
                          ITfCompositionSink* sink,
                          std::u16string_view text,
                          std::size_t caretOffset);

    HRESULT Commit(ITfContext* context,
                   TfEditCookie editCookie,
                   std::u16string_view finalText);

    HRESULT Cancel(ITfContext* context, TfEditCookie editCookie);

    void OnCompositionTerminated(ITfComposition* terminated) noexcept;
    void ReleaseLocal() noexcept;

    [[nodiscard]] bool IsComposing() const noexcept;
    [[nodiscard]] const std::u16string& GetText() const noexcept;
    [[nodiscard]] std::size_t GetCaret() const noexcept;

private:
    ITfComposition* composition_ = nullptr;
    CompositionState state_;
};

#endif  // _WIN32

}  // namespace probhat_feri::ime
