#include "StartupManager.h"

#ifdef _WIN32
#include <windows.h>

#include <vector>
#endif

namespace probhat_feri::settings {

namespace {

#ifdef _WIN32
constexpr wchar_t kRunSubKey[] = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
constexpr wchar_t kRunValueNameW[] = L"ProbhatFeri";

[[nodiscard]] std::wstring Utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) {
        return {};
    }
    const int needed = MultiByteToWideChar(
        CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), nullptr, 0);
    if (needed <= 0) {
        return {};
    }
    std::wstring out(static_cast<std::size_t>(needed), L'\0');
    MultiByteToWideChar(
        CP_UTF8, 0, utf8.data(), static_cast<int>(utf8.size()), out.data(), needed);
    return out;
}

[[nodiscard]] std::string WideToUtf8(const std::wstring& wide) {
    if (wide.empty()) {
        return {};
    }
    const int needed = WideCharToMultiByte(
        CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), nullptr, 0, nullptr, nullptr);
    if (needed <= 0) {
        return {};
    }
    std::string out(static_cast<std::size_t>(needed), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, wide.c_str(), static_cast<int>(wide.size()), out.data(), needed, nullptr, nullptr);
    return out;
}

class Win32RunKeyBackend final : public IAutoStartBackend {
public:
    Status SetEnabled(bool enabled, const std::string& commandLine) override {
        HKEY key = nullptr;
        const LONG openStatus = RegCreateKeyExW(
            HKEY_CURRENT_USER,
            kRunSubKey,
            0,
            nullptr,
            REG_OPTION_NON_VOLATILE,
            KEY_SET_VALUE | KEY_QUERY_VALUE,
            nullptr,
            &key,
            nullptr);
        if (openStatus != ERROR_SUCCESS || key == nullptr) {
            return Status::MakeError(
                StatusCode::InternalError,
                "Failed to open HKCU Run registry key (Win32 error " +
                    std::to_string(openStatus) + ").");
        }

        LONG opStatus = ERROR_SUCCESS;
        if (enabled) {
            if (commandLine.empty()) {
                RegCloseKey(key);
                return Status::MakeError(
                    StatusCode::InvalidArgument,
                    "Auto-start command line must not be empty.");
            }
            const std::wstring wideCmd = Utf8ToWide(commandLine);
            const DWORD byteSize = static_cast<DWORD>((wideCmd.size() + 1) * sizeof(wchar_t));
            opStatus = RegSetValueExW(
                key,
                kRunValueNameW,
                0,
                REG_SZ,
                reinterpret_cast<const BYTE*>(wideCmd.c_str()),
                byteSize);
        } else {
            opStatus = RegDeleteValueW(key, kRunValueNameW);
            if (opStatus == ERROR_FILE_NOT_FOUND) {
                opStatus = ERROR_SUCCESS;
            }
        }

        RegCloseKey(key);
        if (opStatus != ERROR_SUCCESS) {
            return Status::MakeError(
                StatusCode::InternalError,
                "Failed to update Windows auto-start entry (Win32 error " +
                    std::to_string(opStatus) + ").");
        }
        return Status::Ok();
    }

    Status IsEnabled(bool& outEnabled) const override {
        outEnabled = false;
        HKEY key = nullptr;
        const LONG openStatus = RegOpenKeyExW(
            HKEY_CURRENT_USER,
            kRunSubKey,
            0,
            KEY_QUERY_VALUE,
            &key);
        if (openStatus == ERROR_FILE_NOT_FOUND) {
            return Status::Ok();
        }
        if (openStatus != ERROR_SUCCESS || key == nullptr) {
            return Status::MakeError(
                StatusCode::InternalError,
                "Failed to read HKCU Run registry key (Win32 error " +
                    std::to_string(openStatus) + ").");
        }

        DWORD type = 0;
        DWORD size = 0;
        const LONG queryStatus = RegQueryValueExW(
            key, kRunValueNameW, nullptr, &type, nullptr, &size);
        RegCloseKey(key);

        if (queryStatus == ERROR_FILE_NOT_FOUND) {
            outEnabled = false;
            return Status::Ok();
        }
        if (queryStatus != ERROR_SUCCESS) {
            return Status::MakeError(
                StatusCode::InternalError,
                "Failed to query Windows auto-start value (Win32 error " +
                    std::to_string(queryStatus) + ").");
        }

        outEnabled = (type == REG_SZ && size > sizeof(wchar_t));
        return Status::Ok();
    }
};
#else
class UnsupportedPlatformBackend final : public IAutoStartBackend {
public:
    Status SetEnabled(bool, const std::string&) override {
        return Status::MakeError(
            StatusCode::Unsupported,
            "Windows auto-start registration is only available on Microsoft Windows.");
    }

    Status IsEnabled(bool& outEnabled) const override {
        outEnabled = false;
        return Status::MakeError(
            StatusCode::Unsupported,
            "Windows auto-start inspection is only available on Microsoft Windows.");
    }
};
#endif

IAutoStartBackend& DefaultBackend() {
#ifdef _WIN32
    static Win32RunKeyBackend backend;
#else
    static UnsupportedPlatformBackend backend;
#endif
    return backend;
}

}  // namespace

StartupManager::StartupManager()
    : backend_(&DefaultBackend()) {}

StartupManager::StartupManager(IAutoStartBackend& backend)
    : backend_(&backend) {}

std::string StartupManager::GetCurrentExecutablePath() {
#ifdef _WIN32
    std::vector<wchar_t> buffer(MAX_PATH, L'\0');
    while (true) {
        const DWORD copied = GetModuleFileNameW(
            nullptr, buffer.data(), static_cast<DWORD>(buffer.size()));
        if (copied == 0) {
            return {};
        }
        if (copied < buffer.size() - 1) {
            return WideToUtf8(std::wstring(buffer.data(), copied));
        }
        if (buffer.size() >= 32768) {
            return {};
        }
        buffer.resize(buffer.size() * 2, L'\0');
    }
#else
    return {};
#endif
}

std::string StartupManager::BuildStartupCommand(const std::string& exePath) {
    if (exePath.empty()) {
        return {};
    }
    return "\"" + exePath + "\" --autostart";
}

Status StartupManager::SetAutoStartEnabled(bool enabled, const std::string& exePath) {
    if (backend_ == nullptr) {
        return Status::MakeError(StatusCode::InternalError, "Auto-start backend is missing.");
    }
    if (!enabled) {
        return backend_->SetEnabled(false, {});
    }
    const std::string targetExe = exePath.empty() ? GetCurrentExecutablePath() : exePath;
    if (targetExe.empty()) {
        return Status::MakeError(
            StatusCode::InternalError,
            "Could not resolve PROBHAT FERI executable path for auto-start.");
    }
    return backend_->SetEnabled(true, BuildStartupCommand(targetExe));
}

Status StartupManager::IsAutoStartEnabled(bool& outEnabled) const {
    if (backend_ == nullptr) {
        outEnabled = false;
        return Status::MakeError(StatusCode::InternalError, "Auto-start backend is missing.");
    }
    return backend_->IsEnabled(outEnabled);
}

}  // namespace probhat_feri::settings
