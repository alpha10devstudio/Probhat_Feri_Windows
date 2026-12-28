#include "FontInstaller.h"

#include <algorithm>
#include <cctype>

#ifdef _WIN32
#include <windows.h>
#endif

namespace probhat_feri::fonts {

namespace {

[[nodiscard]] char ToLowerAscii(char ch) noexcept {
    return static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
}

[[nodiscard]] std::string ToLowerCopy(std::string_view input) {
    std::string out(input);
    std::transform(out.begin(), out.end(), out.begin(), ToLowerAscii);
    return out;
}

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
    // Use SendMessageTimeoutW so a hung desktop window cannot freeze the IME/installer.
    DWORD_PTR result = 0;
    SendMessageTimeoutW(
        HWND_BROADCAST, WM_FONTCHANGE, 0, 0, SMTO_ABORTIFHUNG, 1000, &result);
}
#endif

}  // namespace

bool FontInstaller::CanInstallFont(FontLicenseStatus status, bool userProvided) noexcept {
    switch (status) {
        case FontLicenseStatus::VerifiedRedistributable:
            return true;
        case FontLicenseStatus::UserProvidedOnly:
            return userProvided;
        case FontLicenseStatus::Unknown:
            // Unverified fonts must never be bundled silently; allow only when
            // explicitly supplied by the user from their own system.
            return userProvided;
        case FontLicenseStatus::DownloadRequired:
        case FontLicenseStatus::Restricted:
        default:
            return false;
    }
}

bool FontInstaller::HasSupportedFontExtension(std::string_view filePath) noexcept {
    const std::size_t dotPos = filePath.find_last_of('.');
    if (dotPos == std::string_view::npos || dotPos + 1 >= filePath.size()) {
        return false;
    }
    const std::string ext = ToLowerCopy(filePath.substr(dotPos));
    return ext == ".ttf" || ext == ".otf" || ext == ".ttc";
}

Status FontInstaller::InstallFont(const FontDescriptor& font,
                                  const FontScanner& scanner,
                                  bool userProvided) {
    if (font.familyName.empty()) {
        return Status::MakeError(
            StatusCode::InvalidArgument, "Font family name must not be empty.");
    }
    if (font.filePath.empty() || !HasSupportedFontExtension(font.filePath)) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Font file path must point to a .ttf, .otf, or .ttc font file.");
    }

    // Resolve license status conservatively against the built-in catalog so a caller
    // cannot accidentally override a Restricted entry with Unknown.
    FontLicenseStatus effectiveStatus = FontScanner::LookupLicenseStatus(font.familyName);
    if (effectiveStatus == FontLicenseStatus::Unknown) {
        effectiveStatus = font.licenseStatus;
    }

    if (!CanInstallFont(effectiveStatus, userProvided)) {
        return Status::MakeError(
            StatusCode::InvalidArgument,
            "Font installation blocked by licensing policy: verify redistribution rights "
            "or install licensed copy directly through Windows.");
    }

    if (IsManagedByApp(font.familyName) || scanner.IsFontInstalled(font.familyName)) {
        return Status::MakeError(
            StatusCode::Conflict,
            "Font is already installed; duplicate installation skipped.");
    }

#ifdef _WIN32
    const std::wstring widePath = Utf8ToWide(font.filePath);
    if (widePath.empty()) {
        return Status::MakeError(
            StatusCode::EncodingError, "Failed to convert font path to UTF-16.");
    }

    const DWORD attrs = GetFileAttributesW(widePath.c_str());
    if (attrs == INVALID_FILE_ATTRIBUTES || (attrs & FILE_ATTRIBUTE_DIRECTORY) != 0) {
        return Status::MakeError(
            StatusCode::NotFound, "Font file was not found on disk.");
    }

    const int addedCount = AddFontResourceExW(widePath.c_str(), 0, nullptr);
    if (addedCount <= 0) {
        return Status::MakeError(
            StatusCode::InternalError, "Windows AddFontResourceExW failed for font file.");
    }

    BroadcastFontChange();

    installedRecords_.push_back(InstalledFontRecord{
        font.familyName, font.filePath, effectiveStatus, userProvided});
    return Status::Ok();
#else
    return Status::MakeError(
        StatusCode::Unsupported,
        "Windows GDI font installation is only available on Microsoft Windows.");
#endif
}

const std::vector<InstalledFontRecord>& FontInstaller::GetInstalledRecords() const noexcept {
    return installedRecords_;
}

const InstalledFontRecord* FontInstaller::FindInstalledRecord(
    std::string_view familyName) const noexcept {
    for (const auto& record : installedRecords_) {
        if (FontScanner::EqualsIgnoreCase(record.familyName, familyName)) {
            return &record;
        }
    }
    return nullptr;
}

bool FontInstaller::IsManagedByApp(std::string_view familyName) const noexcept {
    return FindInstalledRecord(familyName) != nullptr;
}

void FontInstaller::RecordInstalledForTesting(InstalledFontRecord record) {
    if (!IsManagedByApp(record.familyName)) {
        installedRecords_.push_back(std::move(record));
    }
}

bool FontInstaller::RemoveTrackedRecord(std::string_view familyName) {
    const auto it = std::find_if(
        installedRecords_.begin(), installedRecords_.end(),
        [familyName](const InstalledFontRecord& record) {
            return FontScanner::EqualsIgnoreCase(record.familyName, familyName);
        });
    if (it == installedRecords_.end()) {
        return false;
    }
    installedRecords_.erase(it);
    return true;
}

}  // namespace probhat_feri::fonts
