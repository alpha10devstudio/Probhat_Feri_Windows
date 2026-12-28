#include "TextStore.h"

#include <algorithm>
#include <limits>
#include <vector>

namespace probhat_feri::ime {

std::size_t ClampCaretOffset(std::size_t caret, std::size_t textLength) noexcept {
    return std::min(caret, textLength);
}

#ifdef _WIN32

namespace {

static_assert(sizeof(wchar_t) == sizeof(char16_t),
              "Windows wchar_t must match UTF-16 char16_t size.");

template <typename T>
void SafeRelease(T*& ptr) noexcept {
    if (ptr != nullptr) {
        ptr->Release();
        ptr = nullptr;
    }
}

LONG SafeLengthToLong(std::size_t length) noexcept {
    const std::size_t maxLong = static_cast<std::size_t>((std::numeric_limits<LONG>::max)());
    return static_cast<LONG>(std::min(length, maxLong));
}

}  // namespace

HRESULT TextStore::GetSelectionRange(ITfContext* context,
                                     TfEditCookie editCookie,
                                     ITfRange** outRange) noexcept {
    if (context == nullptr || outRange == nullptr) {
        return E_INVALIDARG;
    }
    *outRange = nullptr;

    TF_SELECTION selection = {};
    ULONG fetched = 0;
    const HRESULT hr = context->GetSelection(editCookie, TF_DEFAULT_SELECTION, 1, &selection, &fetched);
    if (FAILED(hr) || fetched == 0 || selection.range == nullptr) {
        SafeRelease(selection.range);
        return FAILED(hr) ? hr : E_FAIL;
    }

    *outRange = selection.range;
    return S_OK;
}

HRESULT TextStore::InsertTextAtSelection(ITfContext* context,
                                         TfEditCookie editCookie,
                                         std::u16string_view text,
                                         ITfRange** outInsertedRange) noexcept {
    if (context == nullptr) {
        return E_INVALIDARG;
    }
    if (outInsertedRange != nullptr) {
        *outInsertedRange = nullptr;
    }

    ITfInsertAtSelection* inserter = nullptr;
    HRESULT hr = context->QueryInterface(
        IID_ITfInsertAtSelection, reinterpret_cast<void**>(&inserter));
    if (FAILED(hr) || inserter == nullptr) {
        SafeRelease(inserter);
        return FAILED(hr) ? hr : E_NOINTERFACE;
    }

    ITfRange* insertedRange = nullptr;
    const WCHAR* rawText = text.empty()
                               ? L""
                               : reinterpret_cast<const WCHAR*>(text.data());
    hr = inserter->InsertTextAtSelection(
        editCookie, 0, rawText, SafeLengthToLong(text.size()), &insertedRange);
    SafeRelease(inserter);

    if (FAILED(hr)) {
        SafeRelease(insertedRange);
        return hr;
    }

    if (insertedRange != nullptr) {
        (void)SetCaretAtEndOfRange(context, editCookie, insertedRange);
    }

    if (outInsertedRange != nullptr) {
        *outInsertedRange = insertedRange;
    } else {
        SafeRelease(insertedRange);
    }

    return S_OK;
}

HRESULT TextStore::ReplaceBeforeCaret(ITfContext* context,
                                      TfEditCookie editCookie,
                                      std::size_t deleteCodeUnits,
                                      std::u16string_view replacement) noexcept {
    if (context == nullptr) {
        return E_INVALIDARG;
    }

    ITfRange* range = nullptr;
    HRESULT hr = GetSelectionRange(context, editCookie, &range);
    if (FAILED(hr) || range == nullptr) {
        SafeRelease(range);
        return hr;
    }

    hr = range->Collapse(editCookie, TF_ANCHOR_START);
    if (SUCCEEDED(hr) && deleteCodeUnits > 0) {
        LONG shifted = 0;
        hr = range->ShiftStart(editCookie, -SafeLengthToLong(deleteCodeUnits), &shifted, nullptr);
    }

    if (SUCCEEDED(hr)) {
        const WCHAR* rawText = replacement.empty()
                                   ? L""
                                   : reinterpret_cast<const WCHAR*>(replacement.data());
        hr = range->SetText(editCookie, 0, rawText, SafeLengthToLong(replacement.size()));
    }

    if (SUCCEEDED(hr)) {
        hr = SetCaretAtEndOfRange(context, editCookie, range);
    }

    SafeRelease(range);
    return hr;
}

HRESULT TextStore::ReadTextBeforeCaret(ITfContext* context,
                                       TfEditCookie editCookie,
                                       std::size_t maxCodeUnits,
                                       std::u16string& outText) {
    outText.clear();
    if (context == nullptr) {
        return E_INVALIDARG;
    }
    if (maxCodeUnits == 0) {
        return S_OK;
    }

    ITfRange* range = nullptr;
    HRESULT hr = GetSelectionRange(context, editCookie, &range);
    if (FAILED(hr) || range == nullptr) {
        SafeRelease(range);
        return hr;
    }

    hr = range->Collapse(editCookie, TF_ANCHOR_START);
    if (SUCCEEDED(hr)) {
        LONG shifted = 0;
        hr = range->ShiftStart(editCookie, -SafeLengthToLong(maxCodeUnits), &shifted, nullptr);
    }

    if (SUCCEEDED(hr)) {
        std::vector<WCHAR> buffer(maxCodeUnits, 0);
        ULONG readCount = 0;
        hr = range->GetText(
            editCookie, 0, buffer.data(), static_cast<ULONG>(buffer.size()), &readCount);
        if (SUCCEEDED(hr) && readCount > 0) {
            outText.assign(reinterpret_cast<const char16_t*>(buffer.data()), readCount);
        }
    }

    SafeRelease(range);
    return hr;
}

HRESULT TextStore::SetCaretAtEndOfRange(ITfContext* context,
                                        TfEditCookie editCookie,
                                        ITfRange* range) noexcept {
    if (context == nullptr || range == nullptr) {
        return E_INVALIDARG;
    }

    ITfRange* caretRange = nullptr;
    HRESULT hr = range->Clone(&caretRange);
    if (FAILED(hr) || caretRange == nullptr) {
        SafeRelease(caretRange);
        return FAILED(hr) ? hr : E_FAIL;
    }

    hr = caretRange->Collapse(editCookie, TF_ANCHOR_END);
    if (SUCCEEDED(hr)) {
        TF_SELECTION selection = {};
        selection.range = caretRange;
        selection.style.ase = TF_AE_NONE;
        selection.style.fInterimChar = FALSE;
        hr = context->SetSelection(editCookie, 1, &selection);
    }

    SafeRelease(caretRange);
    return hr;
}

HRESULT TextStore::SetCaretAtOffsetInRange(ITfContext* context,
                                           TfEditCookie editCookie,
                                           ITfRange* baseRange,
                                           std::size_t caretOffset) noexcept {
    if (context == nullptr || baseRange == nullptr) {
        return E_INVALIDARG;
    }

    ITfRange* caretRange = nullptr;
    HRESULT hr = baseRange->Clone(&caretRange);
    if (FAILED(hr) || caretRange == nullptr) {
        SafeRelease(caretRange);
        return FAILED(hr) ? hr : E_FAIL;
    }

    hr = caretRange->Collapse(editCookie, TF_ANCHOR_START);
    if (SUCCEEDED(hr) && caretOffset > 0) {
        LONG shifted = 0;
        hr = caretRange->ShiftEnd(editCookie, SafeLengthToLong(caretOffset), &shifted, nullptr);
        if (SUCCEEDED(hr)) {
            hr = caretRange->Collapse(editCookie, TF_ANCHOR_END);
        }
    }

    if (SUCCEEDED(hr)) {
        TF_SELECTION selection = {};
        selection.range = caretRange;
        selection.style.ase = TF_AE_NONE;
        selection.style.fInterimChar = FALSE;
        hr = context->SetSelection(editCookie, 1, &selection);
    }

    SafeRelease(caretRange);
    return hr;
}

#endif  // _WIN32

}  // namespace probhat_feri::ime
