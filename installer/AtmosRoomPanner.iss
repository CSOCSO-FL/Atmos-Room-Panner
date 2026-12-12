; Inno Setup script (free: https://jrsoftware.org/isinfo.php) for Atmos Room Panner.
; 1. Build AtmosPanner.cpp in Release and copy AtmosPanner.exe into this folder.
; 2. Open this file in Inno Setup and press Compile. The installer appears in the Output folder.

#define AppName "Atmos Room Panner"
#define AppVer  "1.0"

[Setup]
AppId={{17DC3FDD-8ED6-4FE8-B00D-D923EF136362}
AppName={#AppName}
AppVersion={#AppVer}
AppPublisher=CSOCSO
AppPublisherURL=https://www.youtube.com/@CSOCSO
AppSupportURL=https://github.com/CSOCSO-FL/Atmos-Room-Panner
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
LicenseFile=..\LICENSE
OutputDir=Output
OutputBaseFilename=AtmosRoomPanner-Setup-{#AppVer}
Compression=lzma2
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequiredOverridesAllowed=dialog
; the app creates this mutex while it runs, so Setup asks you to quit it before installing or uninstalling
AppMutex=AtmosRoomPanner_single_instance
UninstallDisplayName={#AppName}

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"; Flags: unchecked

[Files]
Source: "AtmosPanner.exe"; DestDir: "{app}"; DestName: "AtmosRoomPanner.exe"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\{#AppName}"; Filename: "{app}\AtmosRoomPanner.exe"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\AtmosRoomPanner.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\AtmosRoomPanner.exe"; Description: "Start {#AppName}"; Flags: nowait postinstall skipifsilent
