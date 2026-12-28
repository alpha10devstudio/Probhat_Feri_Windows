#include "TextService.h"

#ifdef _WIN32

#include "InputMethodRegistration.h"

#include <olectl.h>
#include <new>

namespace {

HMODULE g_moduleHandle = nullptr;
LONG g_dllRefCount = 0;

template <typename T>
void SafeRelease(T*& ptr) noexcept {
    if (ptr != nullptr) {
        ptr->Release();
        ptr = nullptr;
    }
}

class TextServiceClassFactory final : public IClassFactory {
public:
    TextServiceClassFactory() {
        probhat_feri::ime::IncrementDllRefCount();
    }

    STDMETHODIMP QueryInterface(REFIID riid, void** ppvObj) override {
        if (ppvObj == nullptr) {
            return E_INVALIDARG;
        }
        *ppvObj = nullptr;
        if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_IClassFactory)) {
            *ppvObj = static_cast<IClassFactory*>(this);
            AddRef();
            return S_OK;
        }
        return E_NOINTERFACE;
    }

    STDMETHODIMP_(ULONG) AddRef() override {
        return static_cast<ULONG>(InterlockedIncrement(&refCount_));
    }

    STDMETHODIMP_(ULONG) Release() override {
        const LONG remaining = InterlockedDecrement(&refCount_);
        if (remaining == 0) {
            delete this;
        }
        return static_cast<ULONG>(remaining);
    }

    STDMETHODIMP CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppvObj) override {
        if (ppvObj == nullptr) {
            return E_INVALIDARG;
        }
        *ppvObj = nullptr;

        if (pUnkOuter != nullptr) {
            return CLASS_E_NOAGGREGATION;
        }

        probhat_feri::ime::TextService* service =
            new (std::nothrow) probhat_feri::ime::TextService();
        if (service == nullptr) {
            return E_OUTOFMEMORY;
        }

        const HRESULT hr = service->QueryInterface(riid, ppvObj);
        service->Release();
        return hr;
    }

    STDMETHODIMP LockServer(BOOL fLock) override {
        if (fLock) {
            probhat_feri::ime::IncrementDllRefCount();
        } else {
            probhat_feri::ime::DecrementDllRefCount();
        }
        return S_OK;
    }

private:
    ~TextServiceClassFactory() {
        probhat_feri::ime::DecrementDllRefCount();
    }

    LONG refCount_ = 1;
};

}  // namespace

namespace probhat_feri::ime {

// {4A9C1E7D-8B25-4F31-9E04-6C7D2B1F5A83}
const GUID GUID_PreservedKey_ProvatFeri = {
    0x4a9c1e7d, 0x8b25, 0x4f31, {0x9e, 0x04, 0x6c, 0x7d, 0x2b, 0x1f, 0x5a, 0x83}
};

// {8F3E2D1A-6C49-4B78-A215-3E9F0C8D4B72}
const GUID GUID_PreservedKey_Bijoy52 = {
    0x8f3e2d1a, 0x6c49, 0x4b78, {0xa2, 0x15, 0x3e, 0x9f, 0x0c, 0x8d, 0x4b, 0x72}
};

// {C1D75A4E-2E93-4D62-B801-7F4A9E3C2D65}
const GUID GUID_PreservedKey_English = {
    0xc1d75a4e, 0x2e93, 0x4d62, {0xb8, 0x01, 0x7f, 0x4a, 0x9e, 0x3c, 0x2d, 0x65}
};

void IncrementDllRefCount() noexcept {
    InterlockedIncrement(&g_dllRefCount);
}

void DecrementDllRefCount() noexcept {
    InterlockedDecrement(&g_dllRefCount);
}

LONG GetDllRefCount() noexcept {
    return g_dllRefCount;
}

HMODULE GetModuleHandleInstance() noexcept {
    return g_moduleHandle;
}

TextService::TextService() {
    IncrementDllRefCount();
}

TextService::~TextService() {
    DecrementDllRefCount();
}

STDMETHODIMP TextService::QueryInterface(REFIID riid, void** ppvObj) {
    if (ppvObj == nullptr) {
        return E_INVALIDARG;
    }

    *ppvObj = nullptr;
    if (IsEqualIID(riid, IID_IUnknown) || IsEqualIID(riid, IID_ITfTextInputProcessor)) {
        *ppvObj = static_cast<ITfTextInputProcessor*>(this);
    } else if (IsEqualIID(riid, IID_ITfTextInputProcessorEx)) {
        *ppvObj = static_cast<ITfTextInputProcessorEx*>(this);
    } else if (IsEqualIID(riid, IID_ITfThreadMgrEventSink)) {
        *ppvObj = static_cast<ITfThreadMgrEventSink*>(this);
    } else if (IsEqualIID(riid, IID_ITfKeyEventSink)) {
        *ppvObj = static_cast<ITfKeyEventSink*>(this);
    } else if (IsEqualIID(riid, IID_ITfCompositionSink)) {
        *ppvObj = static_cast<ITfCompositionSink*>(this);
    }

    if (*ppvObj != nullptr) {
        AddRef();
        return S_OK;
    }

    return E_NOINTERFACE;
}

STDMETHODIMP_(ULONG) TextService::AddRef() {
    return static_cast<ULONG>(InterlockedIncrement(&refCount_));
}

STDMETHODIMP_(ULONG) TextService::Release() {
    const LONG remaining = InterlockedDecrement(&refCount_);
    if (remaining == 0) {
        delete this;
    }
    return static_cast<ULONG>(remaining);
}

STDMETHODIMP TextService::Activate(ITfThreadMgr* ptim, TfClientId tid) {
    return ActivateEx(ptim, tid, 0);
}

STDMETHODIMP TextService::ActivateEx(ITfThreadMgr* ptim, TfClientId tid, DWORD dwFlags) {
    if (ptim == nullptr || tid == TF_CLIENTID_NULL) {
        return E_INVALIDARG;
    }

    if (threadMgr_ != nullptr) {
        (void)Deactivate();
    }

    threadMgr_ = ptim;
    threadMgr_->AddRef();
    clientId_ = tid;
    activateFlags_ = dwFlags;

    const Status initStatus = integration_.Initialize();
    if (!initStatus.IsOk()) {
        (void)Deactivate();
        return E_FAIL;
    }

    HRESULT hr = AdviseThreadMgrSink();
    if (FAILED(hr)) {
        (void)Deactivate();
        return hr;
    }

    hr = AdviseKeyEventSink();
    if (FAILED(hr)) {
        (void)Deactivate();
        return hr;
    }

    PreserveEngineHotkeys();
    return S_OK;
}

STDMETHODIMP TextService::Deactivate() {
    if (threadMgr_ != nullptr && clientId_ != TF_CLIENTID_NULL) {
        ITfDocumentMgr* docMgr = nullptr;
        ITfContext* context = nullptr;
        if (SUCCEEDED(threadMgr_->GetFocus(&docMgr)) && docMgr != nullptr) {
            (void)docMgr->GetTop(&context);
        }
        (void)integration_.FlushPendingComposition(context, clientId_, CompositionFlushMode::Cancel);
        SafeRelease(context);
        SafeRelease(docMgr);
    } else {
        integration_.ResetLocalComposition();
    }

    UnpreserveEngineHotkeys();
    UnadviseKeyEventSink();
    UnadviseThreadMgrSink();
    integration_.Shutdown();

    SafeRelease(threadMgr_);
    clientId_ = TF_CLIENTID_NULL;
    activateFlags_ = 0;

    return S_OK;
}

HRESULT TextService::AdviseThreadMgrSink() noexcept {
    if (threadMgr_ == nullptr) {
        return E_UNEXPECTED;
    }

    ITfSource* source = nullptr;
    HRESULT hr = threadMgr_->QueryInterface(IID_ITfSource, reinterpret_cast<void**>(&source));
    if (FAILED(hr) || source == nullptr) {
        SafeRelease(source);
        return FAILED(hr) ? hr : E_NOINTERFACE;
    }

    hr = source->AdviseSink(
        IID_ITfThreadMgrEventSink,
        static_cast<ITfThreadMgrEventSink*>(this),
        &threadMgrEventSinkCookie_);
    SafeRelease(source);
    return hr;
}

void TextService::UnadviseThreadMgrSink() noexcept {
    if (threadMgr_ == nullptr || threadMgrEventSinkCookie_ == TF_INVALID_COOKIE) {
        threadMgrEventSinkCookie_ = TF_INVALID_COOKIE;
        return;
    }

    ITfSource* source = nullptr;
    if (SUCCEEDED(threadMgr_->QueryInterface(IID_ITfSource, reinterpret_cast<void**>(&source))) &&
        source != nullptr) {
        (void)source->UnadviseSink(threadMgrEventSinkCookie_);
    }
    SafeRelease(source);
    threadMgrEventSinkCookie_ = TF_INVALID_COOKIE;
}

HRESULT TextService::AdviseKeyEventSink() noexcept {
    if (threadMgr_ == nullptr || clientId_ == TF_CLIENTID_NULL) {
        return E_UNEXPECTED;
    }

    ITfKeystrokeMgr* keystrokeMgr = nullptr;
    HRESULT hr = threadMgr_->QueryInterface(
        IID_ITfKeystrokeMgr, reinterpret_cast<void**>(&keystrokeMgr));
    if (FAILED(hr) || keystrokeMgr == nullptr) {
        SafeRelease(keystrokeMgr);
        return FAILED(hr) ? hr : E_NOINTERFACE;
    }

    hr = keystrokeMgr->AdviseKeyEventSink(
        clientId_, static_cast<ITfKeyEventSink*>(this), TRUE);
    SafeRelease(keystrokeMgr);
    return hr;
}

void TextService::UnadviseKeyEventSink() noexcept {
    if (threadMgr_ == nullptr || clientId_ == TF_CLIENTID_NULL) {
        return;
    }

    ITfKeystrokeMgr* keystrokeMgr = nullptr;
    if (SUCCEEDED(threadMgr_->QueryInterface(
            IID_ITfKeystrokeMgr, reinterpret_cast<void**>(&keystrokeMgr))) &&
        keystrokeMgr != nullptr) {
        (void)keystrokeMgr->UnadviseKeyEventSink(clientId_);
    }
    SafeRelease(keystrokeMgr);
}

bool TextService::IsAltGrPressedNow() noexcept {
    const bool leftCtrl = (GetKeyState(VK_LCONTROL) & 0x8000) != 0;
    const bool rightCtrl = (GetKeyState(VK_RCONTROL) & 0x8000) != 0;
    const bool leftAlt = (GetKeyState(VK_LMENU) & 0x8000) != 0;
    const bool rightAlt = (GetKeyState(VK_RMENU) & 0x8000) != 0;
    return leftCtrl && rightAlt && !rightCtrl && !leftAlt;
}

void TextService::PreserveEngineHotkeys() noexcept {
    if (threadMgr_ == nullptr || clientId_ == TF_CLIENTID_NULL) {
        return;
    }

    ITfKeystrokeMgr* keystrokeMgr = nullptr;
    if (FAILED(threadMgr_->QueryInterface(
            IID_ITfKeystrokeMgr, reinterpret_cast<void**>(&keystrokeMgr))) ||
        keystrokeMgr == nullptr) {
        SafeRelease(keystrokeMgr);
        return;
    }

    const UINT defaultMods = TF_MOD_CONTROL | TF_MOD_ALT;
    const TF_PRESERVEDKEY pkProvat = {HotkeyManager::kVirtualKeyP, defaultMods};
    const TF_PRESERVEDKEY pkBijoy = {HotkeyManager::kVirtualKeyB, defaultMods};
    const TF_PRESERVEDKEY pkEnglish = {HotkeyManager::kVirtualKeyE, defaultMods};

    const WCHAR descProvat[] = L"PROBHAT FERI (Ctrl + Alt + P)";
    const WCHAR descBijoy[] = L"BIJOY 52 (Ctrl + Alt + B)";
    const WCHAR descEnglish[] = L"English (Ctrl + Alt + E)";

    // Do not silently remap or abort IME activation if an external app occupies a shortcut.
    preservedProvatFeri_ = SUCCEEDED(keystrokeMgr->PreserveKey(
        clientId_, GUID_PreservedKey_ProvatFeri, &pkProvat,
        descProvat, static_cast<ULONG>((sizeof(descProvat) / sizeof(WCHAR)) - 1)));
    preservedBijoy52_ = SUCCEEDED(keystrokeMgr->PreserveKey(
        clientId_, GUID_PreservedKey_Bijoy52, &pkBijoy,
        descBijoy, static_cast<ULONG>((sizeof(descBijoy) / sizeof(WCHAR)) - 1)));
    preservedEnglish_ = SUCCEEDED(keystrokeMgr->PreserveKey(
        clientId_, GUID_PreservedKey_English, &pkEnglish,
        descEnglish, static_cast<ULONG>((sizeof(descEnglish) / sizeof(WCHAR)) - 1)));

    SafeRelease(keystrokeMgr);
}

void TextService::UnpreserveEngineHotkeys() noexcept {
    if (threadMgr_ == nullptr) {
        preservedProvatFeri_ = false;
        preservedBijoy52_ = false;
        preservedEnglish_ = false;
        return;
    }

    ITfKeystrokeMgr* keystrokeMgr = nullptr;
    if (SUCCEEDED(threadMgr_->QueryInterface(
            IID_ITfKeystrokeMgr, reinterpret_cast<void**>(&keystrokeMgr))) &&
        keystrokeMgr != nullptr) {
        const UINT defaultMods = TF_MOD_CONTROL | TF_MOD_ALT;
        if (preservedProvatFeri_) {
            const TF_PRESERVEDKEY pk = {HotkeyManager::kVirtualKeyP, defaultMods};
            (void)keystrokeMgr->UnpreserveKey(GUID_PreservedKey_ProvatFeri, &pk);
        }
        if (preservedBijoy52_) {
            const TF_PRESERVEDKEY pk = {HotkeyManager::kVirtualKeyB, defaultMods};
            (void)keystrokeMgr->UnpreserveKey(GUID_PreservedKey_Bijoy52, &pk);
        }
        if (preservedEnglish_) {
            const TF_PRESERVEDKEY pk = {HotkeyManager::kVirtualKeyE, defaultMods};
            (void)keystrokeMgr->UnpreserveKey(GUID_PreservedKey_English, &pk);
        }
    }
    SafeRelease(keystrokeMgr);

    preservedProvatFeri_ = false;
    preservedBijoy52_ = false;
    preservedEnglish_ = false;
}

// ITfThreadMgrEventSink
STDMETHODIMP TextService::OnInitDocumentMgr(ITfDocumentMgr*) {
    return S_OK;
}

STDMETHODIMP TextService::OnUninitDocumentMgr(ITfDocumentMgr*) {
    return S_OK;
}

STDMETHODIMP TextService::OnSetFocus(ITfDocumentMgr* pdimFocus, ITfDocumentMgr* pdimPrevFocus) {
    if (pdimPrevFocus != nullptr && pdimPrevFocus != pdimFocus) {
        ITfContext* prevContext = nullptr;
        if (SUCCEEDED(pdimPrevFocus->GetTop(&prevContext)) && prevContext != nullptr) {
            (void)integration_.FlushPendingComposition(
                prevContext, clientId_, CompositionFlushMode::Commit);
        } else {
            integration_.ResetLocalComposition();
        }
        SafeRelease(prevContext);
    }
    return S_OK;
}

STDMETHODIMP TextService::OnPushContext(ITfContext*) {
    return S_OK;
}

STDMETHODIMP TextService::OnPopContext(ITfContext*) {
    return S_OK;
}

// ITfKeyEventSink
STDMETHODIMP TextService::OnSetFocus(BOOL) {
    return S_OK;
}

STDMETHODIMP TextService::OnTestKeyDown(ITfContext*, WPARAM wParam, LPARAM lParam, BOOL* pfEaten) {
    if (pfEaten == nullptr) {
        return E_INVALIDARG;
    }
    const KeySnapshot snapshot = TSFIntegration::CaptureWindowsKeySnapshot(wParam, lParam, true);
    const InputEvent input = BuildInputEvent(snapshot);
    *pfEaten = integration_.ShouldEatKey(input) ? TRUE : FALSE;
    return S_OK;
}

STDMETHODIMP TextService::OnTestKeyUp(ITfContext*, WPARAM, LPARAM, BOOL* pfEaten) {
    if (pfEaten == nullptr) {
        return E_INVALIDARG;
    }
    *pfEaten = FALSE;
    return S_OK;
}

STDMETHODIMP TextService::OnKeyDown(ITfContext* pic, WPARAM wParam, LPARAM lParam, BOOL* pfEaten) {
    if (pfEaten == nullptr) {
        return E_INVALIDARG;
    }
    const KeySnapshot snapshot = TSFIntegration::CaptureWindowsKeySnapshot(wParam, lParam, true);
    const InputEvent input = BuildInputEvent(snapshot);
    return integration_.HandleKeyEvent(pic, clientId_, this, input, pfEaten);
}

STDMETHODIMP TextService::OnKeyUp(ITfContext*, WPARAM, LPARAM, BOOL* pfEaten) {
    if (pfEaten == nullptr) {
        return E_INVALIDARG;
    }
    *pfEaten = FALSE;
    return S_OK;
}

STDMETHODIMP TextService::OnPreservedKey(ITfContext* pic, REFGUID rguid, BOOL* pfEaten) {
    if (pfEaten == nullptr) {
        return E_INVALIDARG;
    }
    *pfEaten = FALSE;

    EngineId target = EngineId::None;
    if (IsEqualGUID(rguid, GUID_PreservedKey_ProvatFeri)) {
        target = EngineId::ProvatFeri;
    } else if (IsEqualGUID(rguid, GUID_PreservedKey_Bijoy52)) {
        target = EngineId::Bijoy52;
    } else if (IsEqualGUID(rguid, GUID_PreservedKey_English)) {
        target = EngineId::English;
    }

    if (target == EngineId::None) {
        return S_OK;
    }

    return integration_.HandlePreservedKey(pic, clientId_, target, IsAltGrPressedNow(), pfEaten);
}

// ITfCompositionSink
STDMETHODIMP TextService::OnCompositionTerminated(TfEditCookie, ITfComposition* pComposition) {
    integration_.OnCompositionTerminated(pComposition);
    return S_OK;
}

}  // namespace probhat_feri::ime

BOOL APIENTRY DllMain(HMODULE hModule, DWORD ulReasonForCall, LPVOID) {
    if (ulReasonForCall == DLL_PROCESS_ATTACH) {
        g_moduleHandle = hModule;
        DisableThreadLibraryCalls(hModule);
    }
    return TRUE;
}

STDAPI DllCanUnloadNow() {
    return (probhat_feri::ime::GetDllRefCount() == 0) ? S_OK : S_FALSE;
}

STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, void** ppv) {
    if (ppv == nullptr) {
        return E_INVALIDARG;
    }
    *ppv = nullptr;

    if (!IsEqualCLSID(rclsid, probhat_feri::ime::CLSID_ProbhatFeriTextService)) {
        return CLASS_E_CLASSNOTAVAILABLE;
    }

    TextServiceClassFactory* factory = new (std::nothrow) TextServiceClassFactory();
    if (factory == nullptr) {
        return E_OUTOFMEMORY;
    }

    const HRESULT hr = factory->QueryInterface(riid, ppv);
    factory->Release();
    return hr;
}

STDAPI DllRegisterServer() {
    const HRESULT hr = probhat_feri::ime::RegisterTextService(g_moduleHandle);
    return SUCCEEDED(hr) ? S_OK : SELFREG_E_CLASS;
}

STDAPI DllUnregisterServer() {
    const HRESULT hr = probhat_feri::ime::UnregisterTextService();
    return SUCCEEDED(hr) ? S_OK : SELFREG_E_CLASS;
}

#endif  // _WIN32
