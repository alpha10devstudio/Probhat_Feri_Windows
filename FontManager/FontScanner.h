#pragma once

#include "FontInterface.h"

#include <string>
#include <string_view>
#include <vector>

namespace probhat_feri::fonts {

// Metadata catalog entry documenting known font licensing status.
// Proprietary or unverified fonts must NEVER be silently bundled into the installer.
struct FontLicenseInfo {
    std::string_view familyName;
    FontLicenseStatus status = FontLicenseStatus::Unknown;
    std::string_view licenseName;
    std::string_view note;
};

// Scans fonts installed on Microsoft Windows via GDI EnumFontFamiliesExW.
// Supports injecting a synthetic list for deterministic cross-platform unit tests.
class FontScanner {
public:
    FontScanner() = default;

    Status ScanInstalledFonts();
    void SetScannedFontsForTesting(std::vector<FontDescriptor> fonts);

    [[nodiscard]] const std::vector<FontDescriptor>& GetScannedFonts() const noexcept;
    [[nodiscard]] bool IsFontInstalled(std::string_view familyName) const noexcept;
    [[nodiscard]] const FontDescriptor* FindFont(std::string_view familyName) const noexcept;

    [[nodiscard]] static const std::vector<FontLicenseInfo>& GetKnownLicenseCatalog();
    [[nodiscard]] static FontLicenseStatus LookupLicenseStatus(std::string_view familyName) noexcept;
    [[nodiscard]] static bool EqualsIgnoreCase(std::string_view a, std::string_view b) noexcept;

private:
    static void SortAndDeduplicate(std::vector<FontDescriptor>& fonts);

    std::vector<FontDescriptor> installedFonts_;
};

}  // namespace probhat_feri::fonts
