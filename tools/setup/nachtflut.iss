; Installationsprogramm fuer NACHTFLUT (Inno Setup 6.7). Wird von tools/setup/setup.ps1 aufgerufen.
#ifndef Version
  #define Version "0.0.0"
#endif
#define Root "..\.."

[Setup]
AppId={{6E0B8C1B-6D0B-4E0C-9B1B-2F7C3D9A51E4}
AppName=NACHTFLUT
AppVersion={#Version}
AppVerName=NACHTFLUT {#Version}
AppPublisher=Tim Achteresch
AppPublisherURL=https://github.com/Tim-Achteresch/nachtflut
AppSupportURL=https://github.com/Tim-Achteresch/nachtflut/issues
AppUpdatesURL=https://github.com/Tim-Achteresch/nachtflut/releases
AppCopyright=Tim Achteresch
VersionInfoVersion={#Version}
VersionInfoCompany=Tim Achteresch
VersionInfoDescription=NACHTFLUT Installation
VersionInfoProductName=NACHTFLUT
; Nur fuer diesen Benutzer, deshalb keine Administratorrechte. Spielstand liegt getrennt in %LOCALAPPDATA%\Nachtflut
PrivilegesRequired=lowest
DefaultDirName={localappdata}\Programs\Nachtflut
DisableProgramGroupPage=yes
DisableDirPage=no
DisableWelcomePage=no
UsePreviousAppDir=yes
LicenseFile={#Root}\NUTZUNG.txt
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
AppMutex=NachtflutSpiel
Compression=lzma2/max
SolidCompression=yes
LZMANumBlockThreads=2
WizardStyle=modern dark
WizardImageFile=seite.png
SetupIconFile={#Root}\assets\nachtflut.ico
UninstallDisplayIcon={app}\Nachtflut.exe
UninstallDisplayName=NACHTFLUT
OutputDir={#Root}\build\setup
OutputBaseFilename=Nachtflut-Setup-{#Version}
#ifdef Sign
SignTool=eigen
SignedUninstaller=yes
#endif

[Languages]
Name: "de"; MessagesFile: "compiler:Languages\German.isl"

[Messages]
de.WelcomeLabel2=Dieser Assistent installiert [name/ver] auf deinem Computer.%n%nDu brauchst keine Administratorrechte. Ein vorhandener Spielstand bleibt erhalten.

[Tasks]
Name: "desktop"; Description: "Symbol auf dem Desktop anlegen"

[InstallDelete]
Type: filesandordirs; Name: "{app}\assets"

[Files]
Source: "{#Root}\build\paket\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{autoprograms}\NACHTFLUT"; Filename: "{app}\Nachtflut.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\NACHTFLUT"; Filename: "{app}\Nachtflut.exe"; WorkingDir: "{app}"; Tasks: desktop

[Run]
Filename: "{app}\Nachtflut.exe"; Description: "NACHTFLUT jetzt starten"; WorkingDir: "{app}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: filesandordirs; Name: "{localappdata}\Nachtflut\texturen"
Type: files; Name: "{localappdata}\Nachtflut\log.txt"

[Code]
procedure CurUninstallStepChanged(S: TUninstallStep);
begin
  if (S = usPostUninstall) and FileExists(ExpandConstant('{localappdata}\Nachtflut\settings.txt')) then
    if SuppressibleMsgBox('Sollen auch Spielstand und Einstellungen gelöscht werden?', mbConfirmation, MB_YESNO or MB_DEFBUTTON2, IDNO) = IDYES then
      DelTree(ExpandConstant('{localappdata}\Nachtflut'), True, True, True);
end;
