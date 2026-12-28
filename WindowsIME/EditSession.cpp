#include "EditSession.h"

#ifdef _WIN32

#include <new>
#include <utility>

namespace probhat_feri::ime {

EditSession::EditSession(EditSessionCallback callback)
    : callback_(std::move(callback)) {}

STDMETHODIMP EditSession::QueryInterface(REFIID riid, void** ppvObj) {
    if (ppvObj == nullptr) {
        return E_INVALIDARG;
    }

    *ppvObj = nullptr;
    if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ITfEditSession)) {
        *ppvObj = static_cast<ITfEditSession*>(this);
        AddRef();
        return S_OK;
    }

    return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) EditSession::AddRef() {
    return static_cast<ULONG>(InterlockedIncrement(&refCount_));
}

STDMETHODIMP_(ULONG) EditSession::Release() {
    const LONG remaining = InterlockedDecrement(&refCount_);
    if (remaining == 0) {
        delete this;
    }
    return static_cast<ULONG>(remaining);
}

STDMETHODIMP EditSession::DoEditSession(TfEditCookie ec) {
    if (!callback_) {
        return E_UNEXPECTED;
    }
    return callback_(ec);
}

HRESULT EditSession::Request(ITfContext* context,
                             TfClientId clientId,
                             DWORD flags,
                             EditSessionCallback callback,
                             HRESULT* sessionResult) {
    if (context == nullptr || !callback) {
        return E_INVALIDARG;
    }

    EditSession* session = new (std::nothrow) EditSession(std::move(callback));
    if (session == nullptr) {
        return E_OUTOFMEMORY;
    }

    HRESULT hrSession = E_FAIL;
    const HRESULT hr = context->RequestEditSession(clientId, session, flags, &hrSession);
    session->Release();

    if (sessionResult != nullptr) {
        *sessionResult = hrSession;
    }

    return hr;
}

}  // namespace probhat_feri::ime

#endif  // _WIN32
