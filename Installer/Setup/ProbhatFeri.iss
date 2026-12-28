; PROBHAT FERI WINDOWS — Inno Setup 6 Installer Script
; Produces: PROBHAT-FERI-Setup.exe (x64, Windows 10/11)
; Strict rules:
;   - NO .pdb debug symbols bundled
;   - NO unauthorized proprietary fonts (SutonnyMJ) or unverified fonts (Nikosh) bundled
;   - Clean upgrade support via stable AppId
;   - Proper TSF COM DLL registration/unregistration

#ifndef StageDir
  #define StageDir "..\..\build\stage"
#endif
#ifndef OutputDirPath
  #define OutputDirPath "..\..\build"
#endif
#ifndef AppVersion
  #define AppVersion "0.1.0"
#endif

[Setup]
AppId={{5F2C8A19-7E34-4B61-9D08-3A6E4C1B2F90}
AppName=PROBHAT FERI
AppVersion={#AppVersion}
AppPublisher=Alpha10 Dev Studio
DefaultDirName={autopf}\ProbhatFeri
DefaultGroupName=PROBHAT FERI
OutputDir={#OutputDirPath}
OutputBaseFilename=PROBHAT-FERI-Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.10240
CloseApplications=yes
RestartApplications=no
DisableProgramGroupPage=yes
UninstallDisplayIcon={app}\bin\ProbhatFeri.exe
SetupIconFile=..\..\Resources\Icons\probhat_feri.ico
LicenseFile=..\FontLicense\FONT_LICENSES.md

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut for PROBHAT FERI Settings"; GroupDescription: "Additional shortcuts:"; Flags: unchecked

[Files]
Source: "{#StageDir}\bin\ProbhatFeri.exe"; DestDir: "{app}\bin"; Flags: ignoreversion
Source: "{#StageDir}\bin\ProbhatFeriIme.dll"; DestDir: "{app}\bin"; Flags: ignoreversion restartreplace uninsrestartdelete
Source: "{#StageDir}\Configuration\*"; DestDir: "{app}\Configuration"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#StageDir}\licenses\*"; DestDir: "{app}\licenses"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#StageDir}\scripts\*"; DestDir: "{app}\scripts"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "{#StageDir}\fonts\*"; DestDir: "{app}\fonts"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\PROBHAT FERI"; Filename: "{app}\bin\ProbhatFeri.exe"
Name: "{group}\Uninstall PROBHAT FERI"; Filename: "{uninstallexe}"
Name: "{autodesktop}\PROBHAT FERI"; Filename: "{app}\bin\ProbhatFeri.exe"; Tasks: desktopicon

[Run]
Filename: "powershell.exe"; Parameters: "-NoProfile -ExecutionPolicy Bypass -File ""{app}\scripts\install-fonts.ps1"" -FontsRoot ""{app}\fonts"""; StatusMsg: "Installing approved open-source fonts..."; Flags: runhidden waituntilterminated
Filename: "regsvr32.exe"; Parameters: "/s ""{app}\bin\ProbhatFeriIme.dll"""; StatusMsg: "Registering PROBHAT FERI Windows Input Method (TSF)..."; Flags: runhidden waituntilterminated
Filename: "{app}\bin\ProbhatFeri.exe"; Description: "Launch PROBHAT FERI (Floating Bar)"; Flags: nowait postinstall skipifsilent

[UninstallRun]
Filename: "taskkill.exe"; Parameters: "/IM ProbhatFeri.exe /F"; Flags: runhidden waituntilterminated; RunOnceId: "StopProbhatFeriApp"
Filename: "regsvr32.exe"; Parameters: "/u /s ""{app}\bin\ProbhatFeriIme.dll"""; Flags: runhidden waituntilterminated; RunOnceId: "UnregisterProbhatFeriIme"
