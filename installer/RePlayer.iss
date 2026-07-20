; RePlayer Inno Setup Script
; Build after `cmake --build` + windeployqt so that BuildDir contains
; RePlayer.exe, Qt DLLs, plugins and libmpv-2.dll (FFmpeg is statically
; linked inside libmpv-2.dll).
;
; Usage:
;   iscc /DBuildDir=..\build\Release installer\RePlayer.iss

#ifndef BuildDir
  #define BuildDir "..\build\Release"
#endif

#define MyAppName "RePlayer"
#define MyAppVersion "1.0.0"
#define MyAppPublisher "RePlayer"
#define MyAppExeName "RePlayer.exe"

[Setup]
AppId={{8F3A1B7C-52D4-4E8A-9C1F-A0B1C2D3E4F5}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppName}
DefaultGroupName={#MyAppName}
OutputBaseFilename=RePlayerSetup
OutputDir=output
Compression=lzma2/ultra
SolidCompression=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
WizardStyle=modern
UninstallDisplayIcon={app}\{#MyAppExeName}
ChangesAssociations=yes
; The icon is a binary asset that may be absent from a source checkout;
; without this guard iscc aborts instead of building an unbranded setup.
#if FileExists(AddBackslash(SourcePath) + "..\resources\replayer.ico")
SetupIconFile=..\resources\replayer.ico
#endif

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "turkish"; MessagesFile: "compiler:Languages\Turkish.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"
Name: "associate"; Description: "Register media file associations (MKV, MP4, AVI, MOV, WEBM, FLV)"; GroupDescription: "File associations:"

[Files]
; Application + all runtime dependencies (Qt, plugins, libmpv/FFmpeg)
Source: "{#BuildDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\{cm:UninstallProgram,{#MyAppName}}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Registry]
; ProgIDs + file associations (mirrors src/WindowsIntegration/FileAssociations.cpp)

Root: HKA; Subkey: "Software\Classes\.mkv\OpenWithProgids"; ValueType: string; ValueName: "RePlayer.mkv"; ValueData: ""; Flags: uninsdeletevalue; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.mkv"; ValueType: string; ValueName: ""; ValueData: "Matroska Video"; Flags: uninsdeletekey; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.mkv\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"",0"; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.mkv\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associate

Root: HKA; Subkey: "Software\Classes\.mp4\OpenWithProgids"; ValueType: string; ValueName: "RePlayer.mp4"; ValueData: ""; Flags: uninsdeletevalue; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.mp4"; ValueType: string; ValueName: ""; ValueData: "MP4 Video"; Flags: uninsdeletekey; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.mp4\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"",0"; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.mp4\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associate

Root: HKA; Subkey: "Software\Classes\.avi\OpenWithProgids"; ValueType: string; ValueName: "RePlayer.avi"; ValueData: ""; Flags: uninsdeletevalue; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.avi"; ValueType: string; ValueName: ""; ValueData: "AVI Video"; Flags: uninsdeletekey; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.avi\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"",0"; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.avi\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associate

Root: HKA; Subkey: "Software\Classes\.mov\OpenWithProgids"; ValueType: string; ValueName: "RePlayer.mov"; ValueData: ""; Flags: uninsdeletevalue; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.mov"; ValueType: string; ValueName: ""; ValueData: "QuickTime Video"; Flags: uninsdeletekey; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.mov\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"",0"; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.mov\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associate

Root: HKA; Subkey: "Software\Classes\.webm\OpenWithProgids"; ValueType: string; ValueName: "RePlayer.webm"; ValueData: ""; Flags: uninsdeletevalue; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.webm"; ValueType: string; ValueName: ""; ValueData: "WebM Video"; Flags: uninsdeletekey; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.webm\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"",0"; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.webm\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associate

Root: HKA; Subkey: "Software\Classes\.flv\OpenWithProgids"; ValueType: string; ValueName: "RePlayer.flv"; ValueData: ""; Flags: uninsdeletevalue; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.flv"; ValueType: string; ValueName: ""; ValueData: "Flash Video"; Flags: uninsdeletekey; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.flv\DefaultIcon"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"",0"; Tasks: associate
Root: HKA; Subkey: "Software\Classes\RePlayer.flv\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#MyAppExeName}"" ""%1"""; Tasks: associate

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "{cm:LaunchProgram,{#MyAppName}}"; Flags: nowait postinstall skipifsilent
