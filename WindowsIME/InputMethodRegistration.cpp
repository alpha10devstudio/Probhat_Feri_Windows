#include "InputMethodRegistration.h"

#ifdef _WIN32

#include <msctf.h>
#include <objbase.h>
#include <olectl.h>

#include <array>
#include <cstddef>
#include <cwchar>

namespace probhat_feri::ime {

// {7B4A9F2E-3C1D-4E8B-A605-9D2F1E84C371}
const CLSID CLSID_ProbhatFeriTextService = {
    0x7b4a9f2e, 0x3c1d, 0x4e8b, {0xa6, 0x05, 0x9d, 0x2f, 0x1e, 0x84, 0xc3, 0x71}
};

// {D2E81C6A-5F43-49A7-B812-4C7A0E95F283}
const GUID GUID_ProbhatFeriProfileBnBd = {
    0xd2e81c6a, 0x5f43, 0x49a7, {0xb8, 0x12, 0x4c, 0x7a, 0x0e, 0x95, 0xf2, 0x83}
};

namespace {

template <typename T>
void SafeRelease(T*& ptr) noexcept {
    if (ptr != nullptr) {
        ptr->Release();
        ptr = nullptr;
    }
}

class ComInitGuard {
public:
    ComInitGuard() noexcept {
        hr_ = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        shouldUninit_ = (hr_ == S_OK || hr_ == S_FALSE);
    }

    ~ComInitGuard() noexcept {
        if (shouldUninit_) {
            CoUninitialize();
        }
    }

    ComInitGuard(const ComInitGuard&) = delete;
    ComInitGuard& operator=(const ComInitGuard&) = delete;

    [[nodiscard]] bool IsUsable() const noexcept {
        return SUCCEEDED(hr_) || hr_ == RPC_E_CHANGED_MODE;
    }

private:
    HRESULT hr_ = E_FAIL;
    bool shouldUninit_ = false;
};

constexpr std::array<const GUID*, 3> kRegisteredCategories = {
    &GUID_TFCAT_TIP_KEYBOARD,
    &GUID_TFCAT_TIPCAP_IMMERSIVESUPPORT,
    &GUID_TFCAT_TIPCAP_SYSTRAYSUPPORT,
};

HRESULT RegisterComServer(HMODULE moduleHandle) noexcept {
    if (moduleHandle == nullptr) {
        return E_INVALIDARG;
    }

    wchar_t modulePath[MAX_PATH] = {};
    const DWORD pathLen = GetModuleFileNameW(moduleHandle, modulePath, MAX_PATH);
    if (pathLen == 0 || pathLen >= MAX_PATH) {
        return HRESULT_FROM_WIN32(GetLastError());
    }

    HKEY clsidKey = nullptr;
    LONG result = RegCreateKeyExW(
        HKEY_CLASSES_ROOT,
        kTextServiceClsidSubKey,
        0,
        nullptr,
        REG_OPTION_NON_VOLATILE,
        KEY_WRITE,
        nullptr,
        &clsidKey,
        nullptr);
    if (result != ERROR_SUCCESS) {
        return HRESULT_FROM_WIN32(static_cast<DWORD>(result));
    }

    const DWORD descBytes = static_cast<DWORD>((std::wcslen(kTextServiceDescription) + 1) * sizeof(wchar_t));
    result = RegSetValueExW(
        clsidKey,
        nullptr,
        0,
        REG_SZ,
        reinterpret_cast<const BYTE*>(kTextServiceDescription),
        descBytes);
    RegCloseKey(clsidKey);
    if (result != ERROR_SUCCESS) {
        return HRESULT_FROM_WIN32(static_cast<DWORD>(result));
    }

    HKEY inprocKey = nullptr;
    result = RegCreateKeyExW(
        HKEY_CLASSES_ROOT,
        kTextServiceInprocSubKey,
        0,
        nullptr,
        REG_OPTION_NON_VOLATILE,
        KEY_WRITE,
        nullptr,
        &inprocKey,
        nullptr);
    if (result != ERROR_SUCCESS) {
        return HRESULT_FROM_WIN32(static_cast<DWORD>(result));
    }

    const DWORD pathBytes = static_cast<DWORD>((pathLen + 1) * sizeof(wchar_t));
    result = RegSetValueExW(
        inprocKey,
        nullptr,
        0,
        REG_SZ,
        reinterpret_cast<const BYTE*>(modulePath),
        pathBytes);
    if (result == ERROR_SUCCESS) {
        constexpr wchar_t kThreadingModel[] = L"Apartment";
        const DWORD modelBytes = static_cast<DWORD>(sizeof(kThreadingModel));
        result = RegSetValueExW(
            inprocKey,
            L"ThreadingModel",
            0,
            REG_SZ,
            reinterpret_cast<const BYTE*>(kThreadingModel),
            modelBytes);
    }

    RegCloseKey(inprocKey);
    if (result != ERROR_SUCCESS) {
        return HRESULT_FROM_WIN32(static_cast<DWORD>(result));
    }

    return S_OK;
}

HRESULT UnregisterComServer() noexcept {
    const LONG result = RegDeleteTreeW(HKEY_CLASSES_ROOT, kTextServiceClsidSubKey);
    if (result != ERROR_SUCCESS && result != ERROR_FILE_NOT_FOUND) {
        return HRESULT_FROM_WIN32(static_cast<DWORD>(result));
    }
    return S_OK;
}

HRESULT RegisterTsfProfilesAndCategories(HMODULE moduleHandle) noexcept {
    wchar_t modulePath[MAX_PATH] = {};
    const DWORD pathLen = GetModuleFileNameW(moduleHandle, modulePath, MAX_PATH);
    if (pathLen == 0 || pathLen >= MAX_PATH) {
        return HRESULT_FROM_WIN32(GetLastError());
    }

    ITfInputProcessorProfiles* profiles = nullptr;
    HRESULT hr = CoCreateInstance(
        CLSID_TF_InputProcessorProfiles,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_ITfInputProcessorProfiles,
        reinterpret_cast<void**>(&profiles));
    if (FAILED(hr) || profiles == nullptr) {
        SafeRelease(profiles);
        return FAILED(hr) ? hr : E_FAIL;
    }

    hr = profiles->Register(CLSID_ProbhatFeriTextService);
    if (SUCCEEDED(hr)) {
        const ULONG descLen = static_cast<ULONG>(std::wcslen(kTextServiceDescription));
        hr = profiles->AddLanguageProfile(
            CLSID_ProbhatFeriTextService,
            kProbhatFeriLangId,
            GUID_ProbhatFeriProfileBnBd,
            kTextServiceDescription,
            descLen,
            modulePath,
            static_cast<ULONG>(pathLen),
            0);
    }
    SafeRelease(profiles);
    if (FAILED(hr)) {
        return hr;
    }

    ITfCategoryMgr* categoryMgr = nullptr;
    hr = CoCreateInstance(
        CLSID_TF_CategoryMgr,
        nullptr,
        CLSCTX_INPROC_SERVER,
        IID_ITfCategoryMgr,
        reinterpret_cast<void**>(&categoryMgr));
    if (FAILED(hr) || categoryMgr == nullptr) {
        SafeRelease(categoryMgr);
        return FAILED(hr) ? hr : E_FAIL;
    }

    for (const GUID* category : kRegisteredCategories) {
        const HRESULT catHr = categoryMgr->RegisterCategory(
            CLSID_ProbhatFeriTextService,
            *category,
            CLSID_ProbhatFeriTextService);
        if (FAILED(catHr)) {
            hr = catHr;
            break;
        }
    }

    SafeRelease(categoryMgr);
    return hr;
}

HRESULT UnregisterTsfProfilesAndCategories() noexcept {
    HRESULT firstError = S_OK;

    ITfCategoryMgr* categoryMgr = nullptr;
    if (SUCCEEDED(CoCreateInstance(
            CLSID_TF_CategoryMgr,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_ITfCategoryMgr,
            reinterpret_cast<void**>(&categoryMgr))) &&
        categoryMgr != nullptr) {
        for (const GUID* category : kRegisteredCategories) {
            (void)categoryMgr->UnregisterCategory(
                CLSID_ProbhatFeriTextService,
                *category,
                CLSID_ProbhatFeriTextService);
        }
    }
    SafeRelease(categoryMgr);

    ITfInputProcessorProfiles* profiles = nullptr;
    if (SUCCEEDED(CoCreateInstance(
            CLSID_TF_InputProcessorProfiles,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_ITfInputProcessorProfiles,
            reinterpret_cast<void**>(&profiles))) &&
        profiles != nullptr) {
        (void)profiles->RemoveLanguageProfile(
            CLSID_ProbhatFeriTextService,
            kProbhatFeriLangId,
            GUID_ProbhatFeriProfileBnBd);
        const HRESULT unregHr = profiles->Unregister(CLSID_ProbhatFeriTextService);
        if (FAILED(unregHr) && SUCCEEDED(firstError)) {
            firstError = unregHr;
        }
    }
    SafeRelease(profiles);

    return firstError;
}

}  // namespace

HRESULT RegisterTextService(HMODULE moduleHandle) noexcept {
    ComInitGuard comInit;
    if (!comInit.IsUsable()) {
        return E_FAIL;
    }

    HRESULT hr = RegisterComServer(moduleHandle);
    if (FAILED(hr)) {
        return hr;
    }

    hr = RegisterTsfProfilesAndCategories(moduleHandle);
    if (FAILED(hr)) {
        (void)UnregisterTsfProfilesAndCategories();
        (void)UnregisterComServer();
        return hr;
    }

    return S_OK;
}

HRESULT UnregisterTextService() noexcept {
    ComInitGuard comInit;
    if (!comInit.IsUsable()) {
        return E_FAIL;
    }

    const HRESULT tsfHr = UnregisterTsfProfilesAndCategories();
    const HRESULT comHr = UnregisterComServer();
    return FAILED(tsfHr) ? tsfHr : comHr;
}

}  // namespace probhat_feri::ime

#endif  // _WIN32
