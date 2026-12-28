#pragma once

#ifdef _WIN32

#include <windows.h>

namespace probhat_feri::ime {

// Unique CLSID and TSF language profile GUID for PROBHAT FERI WINDOWS.
extern const CLSID CLSID_ProbhatFeriTextService;
extern const GUID GUID_ProbhatFeriProfileBnBd;

// Primary display metadata registered with Windows TSF.
inline constexpr wchar_t kTextServiceDescription[] = L"PROBHAT FERI";
inline constexpr wchar_t kTextServiceClsidSubKey[] =
    L"CLSID\\{7B4A9F2E-3C1D-4E8B-A605-9D2F1E84C371}";
inline constexpr wchar_t kTextServiceInprocSubKey[] =
    L"CLSID\\{7B4A9F2E-3C1D-4E8B-A605-9D2F1E84C371}\\InprocServer32";
inline constexpr LANGID kProbhatFeriLangId = MAKELANGID(LANG_BENGALI, SUBLANG_BENGALI_BANGLADESH);

// Registers / unregisters the COM InprocServer32 entry, TSF input processor
// profile, and keyboard categories for the given IME DLL module.
HRESULT RegisterTextService(HMODULE moduleHandle) noexcept;
HRESULT UnregisterTextService() noexcept;

}  // namespace probhat_feri::ime

#endif  // _WIN32
