# PROBHAT FERI WINDOWS — Font License Inventory

This file tracks the honest redistribution and bundling status of every font referenced by the three independent input engine collections (`PROBHAT FERI`, `BIJOY 52`, and `ENGLISH`).

> **Important status note:** No `.ttf`, `.otf`, or `.ttc` font binary files are currently bundled inside this repository. License texts are intentionally **not fabricated** here — official upstream license text files must be added alongside any font binary before bundling in Phase 12 (`PROBHAT-FERI-Setup.exe` / `PROBHAT-FERI.msi`).

## License Inventory Table

| Font Family | Engine Collection | Known License | Verification Status | Binary Bundled? | Policy |
|---|---|---|---|---|---|
| `Noto Sans Bengali` | `PROBHAT FERI` (Default) | SIL OFL 1.1 | `VerifiedRedistributable` | No | May be bundled in Phase 12 with official OFL-1.1 text file. |
| `Hind Siliguri` | `PROBHAT FERI` (Recommended) | SIL OFL 1.1 | `VerifiedRedistributable` | No | May be bundled in Phase 12 with official OFL-1.1 text file. |
| `Inter` | `ENGLISH` (Default) | SIL OFL 1.1 | `VerifiedRedistributable` | No | May be bundled in Phase 12 with official OFL-1.1 text file. |
| `Roboto` | `ENGLISH` (Recommended) | Apache 2.0 | `VerifiedRedistributable` | No | May be bundled in Phase 12 with official Apache-2.0 text file. |
| `Nikosh` | `PROBHAT FERI` (Recommended) | Unverified | `Unknown` | No | Must verify official redistribution license before bundling. |
| `SutonnyMJ` | `BIJOY 52` (Default) | Proprietary (Ananda Computers / Mostafa Jabbar) | `Restricted` | No | **MUST NOT bundle or redistribute** without written authorization. User-installed via licensed Windows setup only. |

## Windows IME Font Scope Rule

In Microsoft Windows, an IME controls **text input** and its own **IME UI previews/settings**. Installing a licensed font makes that font available to Windows applications, but the IME does **not** globally override or force document fonts inside Notepad, Microsoft Word, browsers, or other target applications.

## Uninstallation Safety Rule

`FontUninstaller` only removes font resources explicitly registered and tracked by `FontInstaller`. Windows system fonts (such as `Nirmala UI`, `Vrinda`, `Segoe UI`, `Arial`) and pre-existing user fonts are never touched.
