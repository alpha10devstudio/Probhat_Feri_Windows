#pragma once

#ifdef _WIN32

#include <windows.h>
#include <msctf.h>

#include <functional>

namespace probhat_feri::ime {

using EditSessionCallback = std::function<HRESULT(TfEditCookie)>;

// COM wrapper implementing ITfEditSession so all document mutations and queries
// execute safely inside TSF-authorized edit sessions.
class EditSession final : public ITfEditSession {
public:
    explicit EditSession(EditSessionCallback callback);

    // IUnknown
    STDMETHODIMP QueryInterface(REFIID riid, void** ppvObj) override;
    STDMETHODIMP_(ULONG) AddRef() override;
    STDMETHODIMP_(ULONG) Release() override;

    // ITfEditSession
    STDMETHODIMP DoEditSession(TfEditCookie ec) override;

    static HRESULT Request(ITfContext* context,
                           TfClientId clientId,
                           DWORD flags,
                           EditSessionCallback callback,
                           HRESULT* sessionResult = nullptr);

private:
    ~EditSession() = default;

    LONG refCount_ = 1;
    EditSessionCallback callback_;
};

}  // namespace probhat_feri::ime

#endif  // _WIN32
