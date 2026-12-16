; Inno Setup script for the Windows installer of MapMap.
;
; Packs the folder made by windeployqt (MapMap.exe, the Qt libraries and the
; shipped shaders) into one setup program. Built by
; scripts/windows/build_windows.ps1 and by the workflow windows-installer.yml:
;
;   iscc /DAppVersion=1.0.0-beta.2 /DSourceDir=..\..\MapMap /DOutputDir=..\..\dist scripts\windows\mapmap.iss
;
; Inno Setup 6: https://jrsoftware.org/isinfo.php

#ifndef AppVersion
  #define AppVersion "0.0.0"
#endif
#ifndef SourceDir
  #define SourceDir "..\..\MapMap"
#endif
#ifndef OutputDir
  #define OutputDir "..\..\dist"
#endif

#define AppName "MapMap"
#define AppExe "MapMap.exe"

[Setup]
; Never change this id: Windows recognizes later versions as updates by it.
AppId={{6F2C8E61-3B0B-4B7E-9C3A-6E0D5A9C2F41}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher=MapMap contributors
AppPublisherURL=https://mapmap.info
AppSupportURL=https://github.com/mapmapteam/mapmap
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
LicenseFile=..\..\LICENSE
OutputDir={#OutputDir}
OutputBaseFilename=MapMap-{#AppVersion}-windows-x64-setup
SetupIconFile=..\..\resources\app_icons\mapmap.ico
UninstallDisplayIcon={app}\{#AppExe}
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
; Installs for the current user without asking for administrator rights,
; unless the person chooses all users.
PrivilegesRequired=lowest
PrivilegesRequiredOverridesAllowed=dialog
ChangesAssociations=yes

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "french"; MessagesFile: "compiler:Languages\French.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"
Name: "german"; MessagesFile: "compiler:Languages\German.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"; Flags: unchecked
Name: "associate"; Description: "Open MapMap projects (.mmp) with MapMap"; GroupDescription: "File types:"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\..\LICENSE"; DestDir: "{app}"; DestName: "LICENSE.txt"; Flags: ignoreversion

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExe}"
Name: "{group}\{cm:UninstallProgram,{#AppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon

[Registry]
Root: HKA; Subkey: "Software\Classes\.mmp\OpenWithProgids"; ValueType: string; ValueName: "MapMap.Project"; ValueData: ""; Flags: uninsdeletevalue; Tasks: associate
Root: HKA; Subkey: "Software\Classes\MapMap.Project"; ValueType: string; ValueName: ""; ValueData: "MapMap project"; Flags: uninsdeletekey; Tasks: associate
Root: HKA; Subkey: "Software\Classes\MapMap.Project\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: "{app}\{#AppExe},0"; Tasks: associate
Root: HKA; Subkey: "Software\Classes\MapMap.Project\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#AppExe}"" ""%1"""; Tasks: associate

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent
