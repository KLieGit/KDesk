; KDesk PC installer (Inno Setup). Per user: no administrator rights.
#define Version "0.5.0"

[Setup]
AppId={{B7E4C1D2-6A39-4F0E-9C5B-2D8A71F3E604}
AppName=KDesk
AppVersion={#Version}
AppPublisher=KDesk
DefaultDirName={localappdata}\Programs\KDesk
DisableDirPage=no
DisableProgramGroupPage=yes
DisableWelcomePage=no
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
LicenseFile=..\LICENSE
SetupIconFile=..\app\moonlight.ico
UninstallDisplayIcon={app}\KDesk.exe
UninstallDisplayName=KDesk
WizardStyle=modern
WizardImageFile=wizard-side.bmp
WizardSmallImageFile=wizard-small.bmp
Compression=lzma2
SolidCompression=yes
OutputDir=..\build
OutputBaseFilename=KDesk-PC-Setup-{#Version}
CloseApplications=yes
; has Windows refresh the icons it remembers, the shortcut's included
ChangesAssociations=yes

[Languages]
Name: "fr"; MessagesFile: "compiler:Languages\French.isl"

[Tasks]
Name: "desktopicon"; Description: "Créer un raccourci sur le Bureau"

[Files]
Source: "..\build\KDesk\*"; DestDir: "{app}"; Excludes: "uninstall.ps1,vc_redist.x64.exe,\qmltooling\*"; Flags: ignoreversion recursesubdirs createallsubdirs

[InstallDelete]
; left by the 0.1.0 to 0.2.1 installer
Type: files; Name: "{app}\uninstall.ps1"

[Registry]
; its "Apps" entry, which would show KDesk twice
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Uninstall\KDesk"; ValueType: none; Flags: deletekey

[Icons]
Name: "{autoprograms}\KDesk"; Filename: "{app}\KDesk.exe"
Name: "{autodesktop}\KDesk"; Filename: "{app}\KDesk.exe"; Tasks: desktopicon

[Run]
Filename: "{app}\KDesk.exe"; Description: "Lancer KDesk"; Flags: nowait postinstall skipifsilent
