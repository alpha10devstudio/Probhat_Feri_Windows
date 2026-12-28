#include "FontController.h"
#include "FontFallback.h"
#include "FontInstaller.h"
#include "FontScanner.h"
#include "FontSelector.h"
#include "FontUninstaller.h"

#include <iostream>
#include <string>
#include <vector>

namespace {

int gFailures = 0;

void Expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        ++gFailures;
    }
}

using probhat_feri::EngineId;
using probhat_feri::FontDescriptor;
using probhat_feri::FontLicenseStatus;
using probhat_feri::IFontManager;
using probhat_feri::StatusCode;
using probhat_feri::fonts::FontController;
using probhat_feri::fonts::FontFallback;
using probhat_feri::fonts::FontInstaller;
using probhat_feri::fonts::FontScanner;
using probhat_feri::fonts::FontSelector;
using probhat_feri::fonts::FontUninstaller;
using probhat_feri::fonts::InstalledFontRecord;

void TestScannerCatalogAndDeduplication() {
    Expect(FontScanner::LookupLicenseStatus("Noto Sans Bengali") ==
               FontLicenseStatus::VerifiedRedistributable,
           "Noto Sans Bengali must be VerifiedRedistributable.");
    Expect(FontScanner::LookupLicenseStatus("Hind Siliguri") ==
               FontLicenseStatus::VerifiedRedistributable,
           "Hind Siliguri must be VerifiedRedistributable.");
    Expect(FontScanner::LookupLicenseStatus("Inter") ==
               FontLicenseStatus::VerifiedRedistributable,
           "Inter must be VerifiedRedistributable.");
    Expect(FontScanner::LookupLicenseStatus("Roboto") ==
               FontLicenseStatus::VerifiedRedistributable,
           "Roboto must be VerifiedRedistributable.");
    Expect(FontScanner::LookupLicenseStatus("Nikosh") == FontLicenseStatus::Unknown,
           "Nikosh must remain Unknown until redistribution license is verified.");
    Expect(FontScanner::LookupLicenseStatus("SutonnyMJ") == FontLicenseStatus::Restricted,
           "SutonnyMJ must be marked Restricted.");
    Expect(FontScanner::LookupLicenseStatus("sutonnymj") == FontLicenseStatus::Restricted,
           "License lookup must be case-insensitive.");
    Expect(FontScanner::LookupLicenseStatus("NonExistentFont123") ==
               FontLicenseStatus::Unknown,
           "Unknown fonts must default to Unknown license status.");

    FontScanner scanner;
    scanner.SetScannedFontsForTesting({
        {"Noto Sans Bengali", "Noto Sans Bengali", "Beng", "", FontLicenseStatus::Unknown, false, false},
        {"noto sans bengali", "Noto Sans Bengali", "Beng", "", FontLicenseStatus::Unknown, false, false},
        {"SutonnyMJ", "SutonnyMJ", "Latn", "", FontLicenseStatus::Unknown, false, false},
        {"Arial", "Arial", "Latn", "", FontLicenseStatus::Unknown, false, false},
    });

    Expect(scanner.GetScannedFonts().size() == 3,
           "Scanner must deduplicate case-insensitively.");
    Expect(scanner.IsFontInstalled("NOTO SANS BENGALI"),
           "IsFontInstalled must match case-insensitively.");
    const FontDescriptor* sutonny = scanner.FindFont("SutonnyMJ");
    Expect(sutonny != nullptr && sutonny->licenseStatus == FontLicenseStatus::Restricted,
           "FindFont must populate catalog license status for SutonnyMJ.");
    Expect(sutonny != nullptr && sutonny->isInstalled,
           "Scanned fonts must be flagged as installed.");
}

void TestSelectorIndependenceAndDefaults() {
    FontSelector selector;

    const auto provatDefault = selector.GetPreference(EngineId::ProvatFeri);
    const auto bijoyDefault = selector.GetPreference(EngineId::Bijoy52);
    const auto englishDefault = selector.GetPreference(EngineId::English);

    Expect(provatDefault.defaultFontFamily == "Noto Sans Bengali",
           "PROBHAT FERI default font must be Noto Sans Bengali.");
    Expect(bijoyDefault.defaultFontFamily == "SutonnyMJ",
           "BIJOY 52 default font must be SutonnyMJ.");
    Expect(englishDefault.defaultFontFamily == "Inter",
           "ENGLISH default font must be Inter.");
    Expect(!provatDefault.previewSampleUtf16.empty() &&
               !bijoyDefault.previewSampleUtf16.empty() &&
               !englishDefault.previewSampleUtf16.empty(),
           "Each engine must provide a preview sample.");

    Expect(selector.SetSelectedFont(EngineId::ProvatFeri, "Hind Siliguri").IsOk(),
           "Setting PROBHAT FERI font must succeed.");
    Expect(selector.GetPreference(EngineId::ProvatFeri).selectedFontFamily == "Hind Siliguri",
           "PROBHAT FERI selected font must update.");
    Expect(selector.GetPreference(EngineId::Bijoy52).selectedFontFamily == "SutonnyMJ",
           "Changing PROBHAT FERI font must never affect BIJOY 52.");
    Expect(selector.GetPreference(EngineId::English).selectedFontFamily == "Inter",
           "Changing PROBHAT FERI font must never affect ENGLISH.");

    Expect(selector.SetSelectedFont(EngineId::Bijoy52, "SutonnyOMJ").IsOk(),
           "Setting BIJOY 52 font must succeed.");
    Expect(selector.SetSelectedFont(EngineId::English, "Roboto").IsOk(),
           "Setting ENGLISH font must succeed.");

    Expect(selector.GetPreference(EngineId::ProvatFeri).selectedFontFamily == "Hind Siliguri",
           "Changing BIJOY 52/ENGLISH must never affect PROBHAT FERI.");
    Expect(selector.GetPreference(EngineId::Bijoy52).selectedFontFamily == "SutonnyOMJ",
           "BIJOY 52 selection must remain SutonnyOMJ.");
    Expect(selector.GetPreference(EngineId::English).selectedFontFamily == "Roboto",
           "ENGLISH selection must remain Roboto.");

    Expect(selector.SetSelectedFont(EngineId::None, "Arial").code == StatusCode::InvalidArgument,
           "Setting font on EngineId::None must fail.");
    Expect(selector.SetSelectedFont(EngineId::English, "").code == StatusCode::InvalidArgument,
           "Empty font family name must fail.");

    Expect(selector.RestoreDefaultFont(EngineId::ProvatFeri).IsOk(),
           "RestoreDefaultFont for PROBHAT FERI must succeed.");
    Expect(selector.GetPreference(EngineId::ProvatFeri).selectedFontFamily == "Noto Sans Bengali",
           "PROBHAT FERI must restore to Noto Sans Bengali.");
    Expect(selector.GetPreference(EngineId::Bijoy52).selectedFontFamily == "SutonnyOMJ",
           "Restoring PROBHAT FERI must not reset BIJOY 52.");
    Expect(selector.GetPreference(EngineId::English).selectedFontFamily == "Roboto",
           "Restoring PROBHAT FERI must not reset ENGLISH.");

    Expect(selector.RestoreDefaultFont(EngineId::Bijoy52).IsOk(),
           "RestoreDefaultFont for BIJOY 52 must succeed.");
    Expect(selector.GetPreference(EngineId::Bijoy52).selectedFontFamily == "SutonnyMJ",
           "BIJOY 52 must restore to SutonnyMJ.");
    Expect(selector.RestoreDefaultFont(EngineId::English).IsOk(),
           "RestoreDefaultFont for ENGLISH must succeed.");
    Expect(selector.GetPreference(EngineId::English).selectedFontFamily == "Inter",
           "ENGLISH must restore to Inter.");
}

void TestFallbackResolution() {
    FontSelector selector;
    FontScanner emptyScanner;

    // Without scan data, preserve selected font preference.
    Expect(FontFallback::ResolvePreviewFont(
               selector.GetPreference(EngineId::ProvatFeri), emptyScanner) ==
               "Noto Sans Bengali",
           "Without scan data, ResolvePreviewFont must return selected font.");

    // Selected missing, default missing, first available fallback wins.
    FontScanner scanner;
    scanner.SetScannedFontsForTesting({
        {"Hind Siliguri", "Hind Siliguri", "Beng", "", FontLicenseStatus::VerifiedRedistributable, true, false},
        {"Nirmala UI", "Nirmala UI", "Multi", "", FontLicenseStatus::Unknown, true, false},
        {"Segoe UI", "Segoe UI", "Latn", "", FontLicenseStatus::Unknown, true, false},
    });

    Expect(selector.SetSelectedFont(EngineId::ProvatFeri, "MissingCustomBengali").IsOk(),
           "Selecting an arbitrary font name should succeed.");
    Expect(FontFallback::ResolvePreviewFont(
               selector.GetPreference(EngineId::ProvatFeri), scanner) ==
               "Hind Siliguri",
           "PROBHAT FERI fallback should pick Hind Siliguri before Nirmala UI.");
    Expect(FontFallback::ResolvePreviewFont(
               selector.GetPreference(EngineId::Bijoy52), scanner) ==
               "Nirmala UI",
           "BIJOY 52 fallback should pick Nirmala UI when SutonnyMJ/SutonnyOMJ are missing.");
    Expect(FontFallback::ResolvePreviewFont(
               selector.GetPreference(EngineId::English), scanner) ==
               "Segoe UI",
           "ENGLISH fallback should pick Segoe UI when Inter/Roboto are missing.");

    // When selected font is installed, it takes highest priority over default.
    Expect(selector.SetSelectedFont(EngineId::ProvatFeri, "Hind Siliguri").IsOk(),
           "Setting installed fallback font must succeed.");
    Expect(FontFallback::ResolvePreviewFont(
               selector.GetPreference(EngineId::ProvatFeri), scanner) ==
               "Hind Siliguri",
           "Installed selected font must be resolved directly.");

    // When neither selected, default, nor fallbacks are installed, report default honestly.
    FontScanner unrelatedScanner;
    unrelatedScanner.SetScannedFontsForTesting({
        {"Consolas", "Consolas", "Latn", "", FontLicenseStatus::Unknown, true, false},
    });
    Expect(FontFallback::ResolvePreviewFont(
               selector.GetPreference(EngineId::Bijoy52), unrelatedScanner) ==
               "SutonnyMJ",
           "When no candidates are installed, fall back honestly to default font name.");
}

void TestInstallerLicensePolicyAndUninstallerSafety() {
    // Pure licensing policy checks.
    Expect(FontInstaller::CanInstallFont(FontLicenseStatus::VerifiedRedistributable, false),
           "VerifiedRedistributable fonts must be installable from bundle.");
    Expect(FontInstaller::CanInstallFont(FontLicenseStatus::VerifiedRedistributable, true),
           "VerifiedRedistributable fonts must be installable when user-provided.");
    Expect(!FontInstaller::CanInstallFont(FontLicenseStatus::UserProvidedOnly, false),
           "UserProvidedOnly fonts must NOT be installed as bundled fonts.");
    Expect(FontInstaller::CanInstallFont(FontLicenseStatus::UserProvidedOnly, true),
           "UserProvidedOnly fonts may be installed when user-provided.");
    Expect(!FontInstaller::CanInstallFont(FontLicenseStatus::Unknown, false),
           "Unknown-license fonts (e.g. Nikosh) must NOT be bundled silently.");
    Expect(FontInstaller::CanInstallFont(FontLicenseStatus::Unknown, true),
           "Unknown-license fonts may be installed only if user-provided.");
    Expect(!FontInstaller::CanInstallFont(FontLicenseStatus::Restricted, false),
           "Restricted fonts (e.g. SutonnyMJ) must NOT be bundled.");
    Expect(!FontInstaller::CanInstallFont(FontLicenseStatus::Restricted, true),
           "Restricted fonts (e.g. SutonnyMJ) must be blocked by installer policy.");
    Expect(!FontInstaller::CanInstallFont(FontLicenseStatus::DownloadRequired, false),
           "DownloadRequired fonts must not be installed offline.");

    Expect(FontInstaller::HasSupportedFontExtension("C:\\Fonts\\NotoSansBengali.ttf"),
           ".ttf extension must be accepted.");
    Expect(FontInstaller::HasSupportedFontExtension("Inter-Regular.OTF"),
           ".OTF extension must be accepted case-insensitively.");
    Expect(FontInstaller::HasSupportedFontExtension("fonts.ttc"),
           ".ttc extension must be accepted.");
    Expect(!FontInstaller::HasSupportedFontExtension("malware.exe"),
           ".exe extension must be rejected.");
    Expect(!FontInstaller::HasSupportedFontExtension("no_extension"),
           "Extensionless path must be rejected.");

    FontScanner scanner;
    scanner.SetScannedFontsForTesting({
        {"Noto Sans Bengali", "Noto Sans Bengali", "Beng", "", FontLicenseStatus::VerifiedRedistributable, true, false},
        {"Segoe UI", "Segoe UI", "Latn", "", FontLicenseStatus::Unknown, true, false},
    });

    FontInstaller installer;
    // Restricted font must be rejected even if caller lies about licenseStatus = Unknown.
    FontDescriptor restrictedAttempt;
    restrictedAttempt.familyName = "SutonnyMJ";
    restrictedAttempt.filePath = "C:\\Fonts\\SutonnyMJ.ttf";
    restrictedAttempt.licenseStatus = FontLicenseStatus::Unknown;
    Expect(installer.InstallFont(restrictedAttempt, scanner, true).code ==
               StatusCode::InvalidArgument,
           "Catalog-restricted SutonnyMJ must be rejected even if caller passes Unknown.");

    // Unverified bundled font (Nikosh) must be rejected when userProvided = false.
    FontDescriptor unverifiedBundled;
    unverifiedBundled.familyName = "Nikosh";
    unverifiedBundled.filePath = "C:\\Fonts\\Nikosh.ttf";
    Expect(installer.InstallFont(unverifiedBundled, scanner, false).code ==
               StatusCode::InvalidArgument,
           "Unverified Nikosh must be blocked when not explicitly user-provided.");

    // Duplicate installation check against already-scanned font.
    FontDescriptor duplicateNoto;
    duplicateNoto.familyName = "Noto Sans Bengali";
    duplicateNoto.filePath = "C:\\Fonts\\NotoSansBengali.ttf";
    Expect(installer.InstallFont(duplicateNoto, scanner, false).code == StatusCode::Conflict,
           "Installing an already-installed font must return Conflict.");

    // Invalid file path extension must fail before OS call.
    FontDescriptor badPath;
    badPath.familyName = "Hind Siliguri";
    badPath.filePath = "C:\\Fonts\\HindSiliguri.txt";
    Expect(installer.InstallFont(badPath, scanner, false).code == StatusCode::InvalidArgument,
           "Non-font file extension must be rejected.");

    // Uninstaller must refuse to touch Windows system fonts or pre-existing user fonts.
    FontUninstaller uninstaller;
    Expect(!FontUninstaller::CanUninstallFont("Segoe UI", installer),
           "CanUninstallFont must return false for Windows system fonts.");
    Expect(uninstaller.UninstallFont("Segoe UI", installer).code == StatusCode::NotFound,
           "UninstallFont must refuse to remove unmanaged system font Segoe UI.");
    Expect(uninstaller.UninstallFont("Noto Sans Bengali", installer).code == StatusCode::NotFound,
           "UninstallFont must refuse to remove pre-existing font not tracked by app.");

    installer.RecordInstalledForTesting(InstalledFontRecord{
        "Hind Siliguri", "C:\\Fonts\\HindSiliguri.ttf",
        FontLicenseStatus::VerifiedRedistributable, false});
    Expect(FontUninstaller::CanUninstallFont("Hind Siliguri", installer),
           "CanUninstallFont must return true for app-tracked font.");
    Expect(installer.RemoveTrackedRecord("hind siliguri"),
           "RemoveTrackedRecord must remove case-insensitively.");
    Expect(!installer.IsManagedByApp("Hind Siliguri"),
           "Removed record must no longer be tracked.");
}

void TestFontControllerInterfaceAndCollectionSeparation() {
    FontController controller;
    IFontManager& iface = controller;

    controller.GetScanner().SetScannedFontsForTesting({
        {"Noto Sans Bengali", "Noto Sans Bengali", "Beng", "", FontLicenseStatus::VerifiedRedistributable, true, false},
        {"Hind Siliguri", "Hind Siliguri", "Beng", "", FontLicenseStatus::VerifiedRedistributable, true, false},
        {"SutonnyMJ", "SutonnyMJ", "Latn", "", FontLicenseStatus::Restricted, true, false},
        {"Inter", "Inter", "Latn", "", FontLicenseStatus::VerifiedRedistributable, true, false},
        {"Roboto", "Roboto", "Latn", "", FontLicenseStatus::VerifiedRedistributable, true, false},
    });

    Expect(iface.GetAvailableFonts().size() == 5,
           "IFontManager::GetAvailableFonts must expose all scanned fonts.");

    const auto provatFonts = controller.GetAvailableFontsForEngine(EngineId::ProvatFeri);
    const auto bijoyFonts = controller.GetAvailableFontsForEngine(EngineId::Bijoy52);
    const auto englishFonts = controller.GetAvailableFontsForEngine(EngineId::English);

    bool provatHasSutonny = false;
    bool provatHasNotoDefault = false;
    for (const auto& f : provatFonts) {
        if (f.familyName == "SutonnyMJ") {
            provatHasSutonny = true;
        }
        if (f.familyName == "Noto Sans Bengali" && f.isDefaultForEngine) {
            provatHasNotoDefault = true;
        }
    }
    Expect(!provatHasSutonny,
           "Legacy SutonnyMJ must NEVER leak into PROBHAT FERI Unicode font collection.");
    Expect(provatHasNotoDefault,
           "PROBHAT FERI collection must flag Noto Sans Bengali as default.");

    bool bijoyHasSutonnyDefault = false;
    bool bijoyHasInter = false;
    for (const auto& f : bijoyFonts) {
        if (f.familyName == "SutonnyMJ" && f.isDefaultForEngine) {
            bijoyHasSutonnyDefault = true;
        }
        if (f.familyName == "Inter") {
            bijoyHasInter = true;
        }
    }
    Expect(bijoyHasSutonnyDefault,
           "BIJOY 52 collection must flag SutonnyMJ as default.");
    Expect(!bijoyHasInter,
           "ENGLISH Inter font must not appear in BIJOY 52 collection.");

    bool englishHasInterDefault = false;
    bool englishHasSutonny = false;
    for (const auto& f : englishFonts) {
        if (f.familyName == "Inter" && f.isDefaultForEngine) {
            englishHasInterDefault = true;
        }
        if (f.familyName == "SutonnyMJ") {
            englishHasSutonny = true;
        }
    }
    Expect(englishHasInterDefault,
           "ENGLISH collection must flag Inter as default.");
    Expect(!englishHasSutonny,
           "BIJOY SutonnyMJ must not appear in ENGLISH collection.");

    Expect(iface.SetSelectedFont(EngineId::English, "Roboto").IsOk(),
           "IFontManager::SetSelectedFont must update ENGLISH.");
    Expect(iface.ResolvePreviewFont(EngineId::English) == "Roboto",
           "IFontManager::ResolvePreviewFont must return Roboto for ENGLISH.");
    Expect(iface.GetPreference(EngineId::ProvatFeri).selectedFontFamily == "Noto Sans Bengali",
           "PROBHAT FERI must remain unchanged.");
    Expect(iface.RestoreDefaultFont(EngineId::English).IsOk(),
           "IFontManager::RestoreDefaultFont must succeed.");
    Expect(iface.ResolvePreviewFont(EngineId::English) == "Inter",
           "After restore, ENGLISH preview font must return Inter.");

#ifndef _WIN32
    Expect(iface.ScanInstalledFonts().code == StatusCode::Unsupported,
           "Non-Windows host must return Unsupported for GDI ScanInstalledFonts.");
#endif
}

}  // namespace

int main() {
    TestScannerCatalogAndDeduplication();
    TestSelectorIndependenceAndDefaults();
    TestFallbackResolution();
    TestInstallerLicensePolicyAndUninstallerSafety();
    TestFontControllerInterfaceAndCollectionSeparation();

    if (gFailures != 0) {
        std::cerr << "FontManagerTests failed with " << gFailures << " error(s).\n";
        return 1;
    }
    std::cout << "FontManagerTests passed (0 failures).\n";
    return 0;
}
