#pragma once

#include "FontInterface.h"
#include "FontScanner.h"

#include <string>
#include <string_view>
#include <vector>

namespace probhat_feri::fonts {

// Record of a font explicitly registered by PROBHAT FERI so uninstallation
// can never touch Windows system fonts or pre-existing user fonts.
struct InstalledFontRecord {
    std::string familyName;
    std::string filePath;
    FontLicenseStatus licenseStatus = FontLicenseStatus::Unknown;
    bool userProvided = false;
};

// Manages license-checked font registration on Microsoft Windows.
// Proprietary/restricted fonts (e.g., SutonnyMJ) are strictly blocked from
// automated installation or bundling.
class FontInstaller {
public:
    FontInstaller() = default;

    // Pure policy check: determines whether a font with the given license status
    // is permitted to be installed by this application.
    [[nodiscard]] static bool CanInstallFont(FontLicenseStatus status, bool userProvided) noexcept;

    // Checks whether a path uses a supported Windows font extension (.ttf, .otf, .ttc).
    [[nodiscard]] static bool HasSupportedFontExtension(std::string_view filePath) noexcept;

    // Registers a font resource for Windows apps and records it for safe uninstall.
    // Fails with Conflict if already installed, Unsupported on non-Windows hosts,
    // or InvalidArgument when blocked by licensing/path validation.
    Status InstallFont(const FontDescriptor& font, const FontScanner& scanner, bool userProvided);

    [[nodiscard]] const std::vector<InstalledFontRecord>& GetInstalledRecords() const noexcept;
    [[nodiscard]] const InstalledFontRecord* FindInstalledRecord(
        std::string_view familyName) const noexcept;
    [[nodiscard]] bool IsManagedByApp(std::string_view familyName) const noexcept;

    // Test-only helper for exercising FontUninstaller safety checks on non-Windows hosts.
    void RecordInstalledForTesting(InstalledFontRecord record);

    // Removes a tracking record after a verified OS uninstall.
    bool RemoveTrackedRecord(std::string_view familyName);

private:
    std::vector<InstalledFontRecord> installedRecords_;
};

}  // namespace probhat_feri::fonts
