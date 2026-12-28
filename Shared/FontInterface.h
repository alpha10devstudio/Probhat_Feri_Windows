#pragma once

#include "CommonTypes.h"

#include <string>
#include <vector>

namespace probhat_feri {

enum class FontLicenseStatus : std::uint8_t {
    Unknown = 0,
    VerifiedRedistributable = 1,
    UserProvidedOnly = 2,
    DownloadRequired = 3,
    Restricted = 4
};

struct FontDescriptor {
    std::string familyName;
    std::string fullName;
    std::string scriptTag;            // e.g. "Beng", "Latn"
    std::string filePath;             // Optional path when user-provided or installed
    FontLicenseStatus licenseStatus = FontLicenseStatus::Unknown;
    bool isInstalled = false;
    bool isDefaultForEngine = false;
};

// Each engine stores its own independent font preference.
// Changing one engine's font must never alter another engine's settings.
// Note: In Windows, an IME controls text input and IME UI previews; it does not
// globally override the target application's document font.
struct EngineFontPreference {
    EngineId engineId = EngineId::None;
    std::string defaultFontFamily;
    std::string selectedFontFamily;
    std::vector<std::string> fallbackFamilies;
    std::u16string previewSampleUtf16;
};

class IFontManager {
public:
    virtual ~IFontManager() = default;

    virtual Status ScanInstalledFonts() = 0;
    virtual Status RefreshFontList() = 0;

    [[nodiscard]] virtual std::vector<FontDescriptor> GetAvailableFonts() const = 0;
    [[nodiscard]] virtual EngineFontPreference GetPreference(EngineId engineId) const = 0;

    virtual Status SetSelectedFont(EngineId engineId, const std::string& familyName) = 0;
    virtual Status RestoreDefaultFont(EngineId engineId) = 0;

    [[nodiscard]] virtual std::string ResolvePreviewFont(EngineId engineId) const = 0;
};

}  // namespace probhat_feri
