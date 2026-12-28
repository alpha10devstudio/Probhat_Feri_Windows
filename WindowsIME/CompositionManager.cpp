#include "CompositionManager.h"

#include "TextStore.h"

#include <limits>
#include <utility>

namespace probhat_feri::ime {

void CompositionState::Set(std::u16string_view text, std::size_t caret) {
    active_ = true;
    text_.assign(text);
    caret_ = ClampCaretOffset(caret, text_.size());
}

std::u16string CompositionState::Commit() {
    active_ = false;
    caret_ = 0;
    std::u16string committed = std::move(text_);
    text_.clear();
    return committed;
}

void CompositionState::Cancel() noexcept {
    active_ = false;
    text_.clear();
    caret_ = 0;
}

void CompositionState::Clear() noexcept {
    Cancel();
}

bool CompositionState::IsActive() const noexcept {
    return active_;
}

const std::u16string& CompositionState::GetText() const noexcept {
    return text_;
}

std::size_t CompositionState::GetCaret() const noexcept {
    return caret_;
}

#ifdef _WIN32

namespace {

template <typename T>
void SafeRelease(T*& ptr) noexcept {
    if (ptr != nullptr) {
        ptr->Release();
        ptr = nullptr;
    }
}

LONG SafeLengthToLong(std::size_t length) noexcept {
    const std::size_t maxLong = static_cast<std::size_t>((std::numeric_limits<LONG>::max)());
    return static_cast<LONG>(length > maxLong ? maxLong : length);
}

}  // namespace

CompositionManager::~CompositionManager() {
    ReleaseLocal();
}

HRESULT CompositionManager::StartOrUpdate(ITfContext* context,
                                          TfEditCookie editCookie,
                                          ITfCompositionSink* sink,
                                          std::u16string_view text,
                                          std::size_t caretOffset) {
    if (context == nullptr) {
        return E_INVALIDARG;
    }

    if (composition_ == nullptr) {
        ITfContextComposition* contextComp = nullptr;
        HRESULT hr = context->QueryInterface(
            IID_ITfContextComposition, reinterpret_cast<void**>(&contextComp));
        if (FAILED(hr) || contextComp == nullptr) {
            SafeRelease(contextComp);
            return FAILED(hr) ? hr : E_NOINTERFACE;
        }

        ITfRange* selRange = nullptr;
        hr = TextStore::GetSelectionRange(context, editCookie, &selRange);
        if (SUCCEEDED(hr) && selRange != nullptr) {
            hr = contextComp->StartComposition(editCookie, selRange, sink, &composition_);
        }

        SafeRelease(selRange);
        SafeRelease(contextComp);
        if (FAILED(hr) || composition_ == nullptr) {
            SafeRelease(composition_);
            return FAILED(hr) ? hr : E_FAIL;
        }
    }

    ITfRange* compRange = nullptr;
    HRESULT hr = composition_->GetRange(&compRange);
    if (FAILED(hr) || compRange == nullptr) {
        SafeRelease(compRange);
        return FAILED(hr) ? hr : E_FAIL;
    }

    const WCHAR* rawText = text.empty()
                               ? L""
                               : reinterpret_cast<const WCHAR*>(text.data());
    hr = compRange->SetText(editCookie, 0, rawText, SafeLengthToLong(text.size()));
    if (SUCCEEDED(hr)) {
        const std::size_t clampedCaret = ClampCaretOffset(caretOffset, text.size());
        hr = TextStore::SetCaretAtOffsetInRange(context, editCookie, compRange, clampedCaret);
        state_.Set(text, clampedCaret);
    }

    SafeRelease(compRange);
    return hr;
}

HRESULT CompositionManager::Commit(ITfContext* context,
                                   TfEditCookie editCookie,
                                   std::u16string_view finalText) {
    if (context == nullptr) {
        return E_INVALIDARG;
    }

    HRESULT hr = S_OK;
    if (composition_ != nullptr) {
        ITfRange* compRange = nullptr;
        hr = composition_->GetRange(&compRange);
        if (SUCCEEDED(hr) && compRange != nullptr) {
            const WCHAR* rawText = finalText.empty()
                                       ? L""
                                       : reinterpret_cast<const WCHAR*>(finalText.data());
            hr = compRange->SetText(editCookie, 0, rawText, SafeLengthToLong(finalText.size()));
            if (SUCCEEDED(hr)) {
                (void)TextStore::SetCaretAtEndOfRange(context, editCookie, compRange);
            }
        }
        SafeRelease(compRange);
        (void)composition_->EndComposition(editCookie);
        SafeRelease(composition_);
    } else if (!finalText.empty()) {
        hr = TextStore::InsertTextAtSelection(context, editCookie, finalText, nullptr);
    }

    (void)state_.Commit();
    return hr;
}

HRESULT CompositionManager::Cancel(ITfContext* context, TfEditCookie editCookie) {
    if (context == nullptr) {
        return E_INVALIDARG;
    }

    HRESULT hr = S_OK;
    if (composition_ != nullptr) {
        ITfRange* compRange = nullptr;
        hr = composition_->GetRange(&compRange);
        if (SUCCEEDED(hr) && compRange != nullptr) {
            (void)compRange->SetText(editCookie, 0, L"", 0);
            (void)TextStore::SetCaretAtEndOfRange(context, editCookie, compRange);
        }
        SafeRelease(compRange);
        const HRESULT endHr = composition_->EndComposition(editCookie);
        if (FAILED(endHr) && SUCCEEDED(hr)) {
            hr = endHr;
        }
        SafeRelease(composition_);
    }

    state_.Cancel();
    return hr;
}

void CompositionManager::OnCompositionTerminated(ITfComposition* terminated) noexcept {
    if (composition_ != nullptr && (terminated == nullptr || composition_ == terminated)) {
        SafeRelease(composition_);
    }
    state_.Clear();
}

void CompositionManager::ReleaseLocal() noexcept {
    SafeRelease(composition_);
    state_.Clear();
}

bool CompositionManager::IsComposing() const noexcept {
    return composition_ != nullptr && state_.IsActive();
}

const std::u16string& CompositionManager::GetText() const noexcept {
    return state_.GetText();
}

std::size_t CompositionManager::GetCaret() const noexcept {
    return state_.GetCaret();
}

#endif  // _WIN32

}  // namespace probhat_feri::ime
