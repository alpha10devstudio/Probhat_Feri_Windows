# PROBHAT FERI WINDOWS — Font License Inventory

This file tracks the redistribution and bundling status of every font referenced by the three independent input engine collections (`PROBHAT FERI`, `BIJOY 52`, and `ENGLISH`).

> **Current status:** Four license-verified open-source static TrueType fonts (`Noto Sans Bengali`, `Hind Siliguri`, `Inter`, and `Roboto`) are downloaded and bundled with their official upstream license files. Restricted (`SutonnyMJ`) and unverified (`Nikosh`) font binaries remain **strictly excluded**.

## License Inventory Table

| Font Family | Engine Collection | License | Verification Status | Binary Bundled? | Files & Official License |
|---|---|---|---|---|---|
| `Noto Sans Bengali` | `PROBHAT FERI` (Default) | SIL OFL 1.1 | `VerifiedRedistributable` | **Yes** | `Regular`, `Bold` + `OFL.txt` (`FontManager/ProvatFeriFonts/NotoSansBengali/`) |
| `Hind Siliguri` | `PROBHAT FERI` (Recommended) | SIL OFL 1.1 | `VerifiedRedistributable` | **Yes** | `Regular`, `Medium`, `Bold` + `OFL.txt` (`FontManager/ProvatFeriFonts/HindSiliguri/`) |
| `Inter` | `ENGLISH` (Default) | SIL OFL 1.1 | `VerifiedRedistributable` | **Yes** | `Regular`, `Bold` + `OFL.txt` (`FontManager/EnglishFonts/Inter/`) |
| `Roboto` | `ENGLISH` (Recommended) | Apache 2.0 | `VerifiedRedistributable` | **Yes** | `Regular`, `Bold` + `LICENSE.txt` (`FontManager/EnglishFonts/Roboto/`) |
| `Nikosh` | `PROBHAT FERI` (Recommended) | Unverified | `Unknown` | No | Must verify official redistribution license before bundling. |
| `SutonnyMJ` | `BIJOY 52` (Default) | Proprietary (Ananda Computers / Mostafa Jabbar) | `Restricted` | No | **MUST NOT bundle or redistribute** without written authorization. User-installed via licensed Windows setup only. |

## Windows IME Font Scope Rule

In Microsoft Windows, an IME controls **text input** and its own **IME UI previews/settings**. Installing a licensed font makes that font available to Windows applications, but the IME does **not** globally override or force document fonts inside Notepad, Microsoft Word, browsers, or other target applications.

## Uninstallation Safety Rule

`FontUninstaller` only removes font resources explicitly registered and tracked by `FontInstaller`. Windows system fonts (such as `Nirmala UI`, `Vrinda`, `Segoe UI`, `Arial`) and pre-existing user fonts are never touched.
