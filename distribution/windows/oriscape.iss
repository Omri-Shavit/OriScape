; Build: ISCC /DAppVersion=0.1.0 /DSourceDir=C:\path\to\install-tree oriscape.iss
#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #error Pass /DSourceDir=<inkscape install tree>
#endif

[Setup]
AppId={{D7670389-D1D3-4976-90FB-CD21A1A6A993}
AppName=OriScape
AppVersion={#AppVersion}
AppPublisher=Omri Shavit
AppPublisherURL=https://omri-shavit.github.io/OriScape/
DefaultDirName={autopf}\OriScape
DefaultGroupName=OriScape
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ArchitecturesInstallIn64BitMode=x64compatible
ArchitecturesAllowed=x64compatible
OutputBaseFilename=OriScape-Setup-{#AppVersion}
Compression=lzma2/max
SolidCompression=yes
CloseApplications=yes
UninstallDisplayIcon={app}\bin\inkscape.exe
DisableProgramGroupPage=yes
WizardStyle=modern

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Excludes: "include\*,Run Inkscape*,*.a,*.pdb"; Flags: recursesubdirs ignoreversion
Source: "oriscape-launcher.ps1"; DestDir: "{app}"; Flags: ignoreversion

[Dirs]
Name: "{app}"

[Icons]
Name: "{autoprograms}\OriScape"; Filename: "{sys}\WindowsPowerShell\v1.0\powershell.exe"; \
  Parameters: "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File ""{app}\oriscape-launcher.ps1"""; \
  IconFilename: "{app}\bin\inkscape.exe"; WorkingDir: "{app}"
Name: "{autodesktop}\OriScape"; Filename: "{sys}\WindowsPowerShell\v1.0\powershell.exe"; \
  Parameters: "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File ""{app}\oriscape-launcher.ps1"""; \
  IconFilename: "{app}\bin\inkscape.exe"; WorkingDir: "{app}"; Tasks: desktopicon

[Tasks]
Name: "desktopicon"; Description: "Create a desktop shortcut"

[Run]
Filename: "{sys}\WindowsPowerShell\v1.0\powershell.exe"; \
  Parameters: "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File ""{app}\oriscape-launcher.ps1"""; \
  Description: "Launch OriScape"; Flags: postinstall nowait skipifsilent

[Code]
procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then
    SaveStringToFile(ExpandConstant('{app}\version.txt'), '{#AppVersion}' + #13#10, False);
end;
