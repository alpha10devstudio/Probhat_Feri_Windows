#include "FontScanner.h"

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

#ifdef _WIN32
[[nodiscard]] std::string WideToUtf8(const wchar_t* wide) {
    if (wide == nullptr || wide[0] == L'\0') {
        return {};
    }
    const int needed = WideCharToMultiByte(
        CP_UTF8, 0, wide, -1, nullptr, 0, nullptr, nullptr);
    if (needed <= 1) {
        return {};
    }
    std::string out(static_cast<std::size_t>(needed - 1), '\0');
    WideCharToMultiByte(
        CP_UTF8, 0, wide, -1, out.data(), needed, nullptr, nullptr);
    return out;
}

int CALLBACK EnumFontFamiliesCallback(
    const LOGFONTW* lpelfe,
    const TEXTMETRICW*,
    DWORD,
    LPARAM lParam) {
    if (lpelfe == nullptr || lParam == 0) {
        return 1;
    }
    // Skip vertical '@' rotated GDI font aliases.
    if (lpelfe->lfFaceName[0] == L'\0' || lpelfe->lfFaceName[0] == L'@') {
        return 1;
    }

    auto* outFonts = reinterpret_cast<std::vector<FontDescriptor>*>(lParam);
    FontDescriptor desc;
    desc.familyName = WideToUtf8(lpelfe->lfFaceName);
    desc.fullName = desc.familyName;
    desc.scriptTag = (lpelfe->lfCharSet == ANSI_CHARSET || lpelfe->lfCharSet == DEFAULT_CHARSET)
                         ? "Latn/Multi"
                         : "Multi";
    desc.licenseStatus = FontScanner::LookupLicenseStatus(desc.familyName);
    desc.isInstalled = true;
    outFonts->push_back(std::move(desc));
    return 1;
}
#endif

}  // namespace

bool FontScanner::EqualsIgnoreCase(std::string_view a, std::string_view b) noexcept {
    if (a.size() != b.size()) {
        return false;
    }
    for (std::size_t i = 0; i < a.size(); ++i) {
        if (ToLowerAscii(a[i]) != ToLowerAscii(b[i])) {
            return false;
        }
    }
    return true;
}

const std::vector<FontLicenseInfo>& FontScanner::GetKnownLicenseCatalog() {
    static const std::vector<FontLicenseInfo> kCatalog = {
        {"Noto Sans Bengali", FontLicenseStatus::VerifiedRedistributable, "SIL OFL 1.1",
         "Redistributable with OFL notice; binary font file not yet bundled."},
        {"Hind Siliguri", FontLicenseStatus::VerifiedRedistributable, "SIL OFL 1.1",
         "Redistributable with OFL notice; binary font file not yet bundled."},
        {"Inter", FontLicenseStatus::VerifiedRedistributable, "SIL OFL 1.1",
         "Redistributable with OFL notice; binary font file not yet bundled."},
        {"Roboto", FontLicenseStatus::VerifiedRedistributable, "Apache 2.0",
         "Redistributable with Apache 2.0 notice; binary font file not yet bundled."},
        {"Nikosh", FontLicenseStatus::Unknown, "Unverified",
         "Redistribution terms must be verified before bundling into installer."},
        {"SutonnyMJ", FontLicenseStatus::Restricted, "Proprietary (Ananda Computers)",
         "Do NOT bundle or redistribute without written authorization; user-installed only."},
    };
    return kCatalog;
}

FontLicenseStatus FontScanner::LookupLicenseStatus(std::string_view familyName) noexcept {
    for (const auto& info : GetKnownLicenseCatalog()) {
        if (EqualsIgnoreCase(info.familyName, familyName)) {
            return info.status;
        }
    }
    return FontLicenseStatus::Unknown;
}

void FontScanner::SortAndDeduplicate(std::vector<FontDescriptor>& fonts) {
    std::sort(fonts.begin(), fonts.end(),
              [](const FontDescriptor& a, const FontDescriptor& b) {
                  std::string la = a.familyName;
                  std::string lb = b.familyName;
                  std::transform(la.begin(), la.end(), la.begin(), ToLowerAscii);
                  std::transform(lb.begin(), lb.end(), lb.begin(), ToLowerAscii);
                  return la < lb;
              });

    fonts.erase(
        std::unique(fonts.begin(), fonts.end(),
                    [](const FontDescriptor& a, const FontDescriptor& b) {
                        return EqualsIgnoreCase(a.familyName, b.familyName);
                    }),
        fonts.end());
}

Status FontScanner::ScanInstalledFonts() {
#ifdef _WIN32
    std::vector<FontDescriptor> found;
    HDC hdc = GetDC(nullptr);
    if (hdc == nullptr) {
        return Status::MakeError(
            StatusCode::InternalError, "GetDC(nullptr) failed while scanning Windows fonts.");
    }

    LOGFONTW lf{};
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfFaceName[0] = L'\0';
    EnumFontFamiliesExW(hdc, &lf, EnumFontFamiliesCallback,
                        reinterpret_cast<LPARAM>(&found), 0);
    ReleaseDC(nullptr, hdc);

    SortAndDeduplicate(found);
    installedFonts_ = std::move(found);
    return Status::Ok();
#else
    return Status::MakeError(
        StatusCode::Unsupported,
        "Windows GDI font scanning is only available on Microsoft Windows.");
#endif
}

void FontScanner::SetScannedFontsForTesting(std::vector<FontDescriptor> fonts) {
    for (auto& font : fonts) {
        if (font.licenseStatus == FontLicenseStatus::Unknown) {
            font.licenseStatus = LookupLicenseStatus(font.familyName);
        }
        font.isInstalled = true;
    }
    SortAndDeduplicate(fonts);
    installedFonts_ = std::move(fonts);
}

const std::vector<FontDescriptor>& FontScanner::GetScannedFonts() const noexcept {
    return installedFonts_;
}

bool FontScanner::IsFontInstalled(std::string_view familyName) const noexcept {
    return FindFont(familyName) != nullptr;
}

const FontDescriptor* FontScanner::FindFont(std::string_view familyName) const noexcept {
    for (const auto& font : installedFonts_) {
        if (EqualsIgnoreCase(font.familyName, familyName)) {
            return &font;
        }
    }
    return nullptr;
}

}  // namespace probhat_feri::fonts
