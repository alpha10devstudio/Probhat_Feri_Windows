#pragma once

#include <cstddef>
#include <string>
#include <string_view>

#ifdef _WIN32
#include <windows.h>
#include <msctf.h>
#endif

namespace probhat_feri::ime {

// OS-independent UTF-16 caret and span helpers (unit-tested on all platforms).
[[nodiscard]] std::size_t ClampCaretOffset(std::size_t caret, std::size_t textLength) noexcept;

#ifdef _WIN32

// Document text, selection, and caret helpers operating strictly inside a valid
// TSF edit session (TfEditCookie).
class TextStore {
public:
    static HRESULT GetSelectionRange(ITfContext* context,
                                     TfEditCookie editCookie,
                                     ITfRange** outRange) noexcept;

    static HRESULT InsertTextAtSelection(ITfContext* context,
                                         TfEditCookie editCookie,
                                         std::u16string_view text,
                                         ITfRange** outInsertedRange = nullptr) noexcept;

    static HRESULT ReplaceBeforeCaret(ITfContext* context,
                                      TfEditCookie editCookie,
                                      std::size_t deleteCodeUnits,
                                      std::u16string_view replacement) noexcept;

    static HRESULT ReadTextBeforeCaret(ITfContext* context,
                                       TfEditCookie editCookie,
                                       std::size_t maxCodeUnits,
                                       std::u16string& outText);

    static HRESULT SetCaretAtEndOfRange(ITfContext* context,
                                        TfEditCookie editCookie,
                                        ITfRange* range) noexcept;

    static HRESULT SetCaretAtOffsetInRange(ITfContext* context,
                                           TfEditCookie editCookie,
                                           ITfRange* baseRange,
                                           std::size_t caretOffset) noexcept;
};

#endif  // _WIN32

}  // namespace probhat_feri::ime
