#include "FontUninstaller.h"

#ifdef _WIN32
#include <windows.h>
#endif

namespace probhat_feri::fonts {

namespace {

#ifdef _WIN32
[[nodiscard]] std::wstring Utf8ToWide(const std::string& utf8) {
    if (utf8.empty()) {
        return {};
    }
    const int needed = MultiByteToWideChar(
        CP_UTF8, 0, utf8.c_str(), -1, nullptr, 0);
    if (needed <= 1) {
        return {};
    }
    std::wstring out(static_cast<std::size_t>(needed - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, utf8.c_str(), -1, out.data(), needed);
    return out;
}

void BroadcastFontChange() noexcept {
    DWORD_PTR result = 0;
    SendMessageTimeoutW(
        HWND_BROADCAST, WM_FONTCHANGE, 0, 0, SMTO_ABORTIFHUNG, 1000, &result);
}
#endif

}  // namespace

bool FontUninstaller::CanUninstallFont(std::string_view familyName,
                                       const FontInstaller& installer) noexcept {
    return !familyName.empty() && installer.IsManagedByApp(familyName);
}

Status FontUninstaller::UninstallFont(const std::string& familyName,
                                      FontInstaller& installer) {
    if (familyName.empty()) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Font family name must not be empty.");
    }

    const InstalledFontRecord* record = installer.FindInstalledRecord(familyName);
    if (record == nullptr) {
        return Status::MakeError(
            StatusCode::NotFound,
            "Refusing to uninstall font that was not installed by PROBHAT FERI.");
    }

#ifdef _WIN32
    const std::wstring widePath = Utf8ToWide(record->filePath);
    if (widePath.empty()) {
        return Status::MakeError(
            StatusCode::EncodingError, "Failed to convert font path to UTF-16.");
    }

    if (!RemoveFontResourceExW(widePath.c_str(), 0, nullptr)) {
        return Status::MakeError(
            StatusCode::InternalError, "Windows RemoveFontResourceExW failed.");
    }

    BroadcastFontChange();
    installer.RemoveTrackedRecord(familyName);
    return Status::Ok();
#else
    return Status::MakeError(
        StatusCode::Unsupported,
        "Windows GDI font uninstallation is only available on Microsoft Windows.");
#endif
}

}  // namespace probhat_feri::fonts
