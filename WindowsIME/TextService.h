#pragma once

#ifdef _WIN32

#include <windows.h>
#include <msctf.h>

#include "TSFIntegration.h"

namespace probhat_feri::ime {

// COM module reference helpers required by DllCanUnloadNow / DllRegisterServer.
void IncrementDllRefCount() noexcept;
void DecrementDllRefCount() noexcept;
LONG GetDllRefCount() noexcept;
HMODULE GetModuleHandleInstance() noexcept;

// Dedicated TSF preserved-key GUIDs for the three final shortcuts:
// Ctrl+Alt+P (PROBHAT FERI), Ctrl+Alt+B (BIJOY 52), Ctrl+Alt+E (ENGLISH).
extern const GUID GUID_PreservedKey_ProvatFeri;
extern const GUID GUID_PreservedKey_Bijoy52;
extern const GUID GUID_PreservedKey_English;

// Core Windows Text Services Framework (TSF) Text Input Processor.
class TextService final : public ITfTextInputProcessorEx,
                          public ITfThreadMgrEventSink,
                          public ITfKeyEventSink,
                          public ITfCompositionSink {
public:
    TextService();

    // IUnknown
    STDMETHODIMP QueryInterface(REFIID riid, void** ppvObj) override;
    STDMETHODIMP_(ULONG) AddRef() override;
    STDMETHODIMP_(ULONG) Release() override;

    // ITfTextInputProcessor
    STDMETHODIMP Activate(ITfThreadMgr* ptim, TfClientId tid) override;
    STDMETHODIMP Deactivate() override;

    // ITfTextInputProcessorEx
    STDMETHODIMP ActivateEx(ITfThreadMgr* ptim, TfClientId tid, DWORD dwFlags) override;

    // ITfThreadMgrEventSink
    STDMETHODIMP OnInitDocumentMgr(ITfDocumentMgr* pdim) override;
    STDMETHODIMP OnUninitDocumentMgr(ITfDocumentMgr* pdim) override;
    STDMETHODIMP OnSetFocus(ITfDocumentMgr* pdimFocus, ITfDocumentMgr* pdimPrevFocus) override;
    STDMETHODIMP OnPushContext(ITfContext* pic) override;
    STDMETHODIMP OnPopContext(ITfContext* pic) override;

    // ITfKeyEventSink
    STDMETHODIMP OnSetFocus(BOOL fForeground) override;
    STDMETHODIMP OnTestKeyDown(ITfContext* pic, WPARAM wParam, LPARAM lParam, BOOL* pfEaten) override;
    STDMETHODIMP OnTestKeyUp(ITfContext* pic, WPARAM wParam, LPARAM lParam, BOOL* pfEaten) override;
    STDMETHODIMP OnKeyDown(ITfContext* pic, WPARAM wParam, LPARAM lParam, BOOL* pfEaten) override;
    STDMETHODIMP OnKeyUp(ITfContext* pic, WPARAM wParam, LPARAM lParam, BOOL* pfEaten) override;
    STDMETHODIMP OnPreservedKey(ITfContext* pic, REFGUID rguid, BOOL* pfEaten) override;

    // ITfCompositionSink
    STDMETHODIMP OnCompositionTerminated(TfEditCookie ecWrite, ITfComposition* pComposition) override;

private:
    ~TextService();

    HRESULT AdviseThreadMgrSink() noexcept;
    void UnadviseThreadMgrSink() noexcept;
    HRESULT AdviseKeyEventSink() noexcept;
    void UnadviseKeyEventSink() noexcept;
    void PreserveEngineHotkeys() noexcept;
    void UnpreserveEngineHotkeys() noexcept;
    static bool IsAltGrPressedNow() noexcept;

    LONG refCount_ = 1;
    ITfThreadMgr* threadMgr_ = nullptr;
    TfClientId clientId_ = TF_CLIENTID_NULL;
    DWORD threadMgrEventSinkCookie_ = TF_INVALID_COOKIE;
    DWORD activateFlags_ = 0;
    bool preservedProvatFeri_ = false;
    bool preservedBijoy52_ = false;
    bool preservedEnglish_ = false;
    TSFIntegration integration_;
};

}  // namespace probhat_feri::ime

#endif  // _WIN32
