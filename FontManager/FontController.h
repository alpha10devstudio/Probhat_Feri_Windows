#pragma once

#include "FontFallback.h"
#include "FontInstaller.h"
#include "FontInterface.h"
#include "FontScanner.h"
#include "FontSelector.h"
#include "FontUninstaller.h"

#include <string>
#include <vector>

namespace probhat_feri::fonts {

// Coordinates scanning, independent per-engine font selection, fallback preview
// resolution, and license-guarded font installation/uninstallation.
//
// Important Windows IME rule: fonts selected here drive IME UI previews and
// optional licensed font availability; they do not force unrelated apps
// (Notepad, Word, browsers) to overwrite their document font choices.
class FontController final : public IFontManager {
public:
    FontController() = default;

    Status ScanInstalledFonts() override;
    Status RefreshFontList() override;

    [[nodiscard]] std::vector<FontDescriptor> GetAvailableFonts() const override;
    [[nodiscard]] std::vector<FontDescriptor> GetAvailableFontsForEngine(EngineId engineId) const;

    [[nodiscard]] EngineFontPreference GetPreference(EngineId engineId) const override;
    Status SetSelectedFont(EngineId engineId, const std::string& familyName) override;
    Status RestoreDefaultFont(EngineId engineId) override;

    [[nodiscard]] std::string ResolvePreviewFont(EngineId engineId) const override;

    [[nodiscard]] FontScanner& GetScanner() noexcept;
    [[nodiscard]] const FontScanner& GetScanner() const noexcept;

    [[nodiscard]] FontSelector& GetSelector() noexcept;
    [[nodiscard]] const FontSelector& GetSelector() const noexcept;

    [[nodiscard]] FontInstaller& GetInstaller() noexcept;
    [[nodiscard]] const FontInstaller& GetInstaller() const noexcept;

    [[nodiscard]] FontUninstaller& GetUninstaller() noexcept;
    [[nodiscard]] const FontUninstaller& GetUninstaller() const noexcept;

private:
    FontScanner scanner_;
    FontSelector selector_;
    FontInstaller installer_;
    FontUninstaller uninstaller_;
};

}  // namespace probhat_feri::fonts
