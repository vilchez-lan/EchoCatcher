; ECHO CATCHER VST3 - Windows 64-bit Installer Script (Inno Setup 6)

#define MyAppName      "ECHO CATCHER VST3"
#define MyAppVersion   "1.0.0"
#define MyAppPublisher "Vilchez Audio"

[Setup]
AppId={{8F4C9A21-6B3E-4D72-9A55-EC40CA7C4E70}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={commoncf64}\VST3
DisableDirPage=no
DirExistsWarning=no
UsePreviousAppDir=yes
DisableProgramGroupPage=yes
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
PrivilegesRequiredOverridesAllowed=dialog
WizardStyle=modern
Compression=lzma2/ultra64
SolidCompression=yes
OutputDir=Output
OutputBaseFilename=EchoCatcher_Setup_Win64
UninstallDisplayName={#MyAppName}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Files]
Source: "..\build\EchoCatcher_artefacts\Release\VST3\EchoCatcher.vst3\*"; DestDir: "{app}\EchoCatcher.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs

[UninstallDelete]
Type: filesandordirs; Name: "{app}\EchoCatcher.vst3"
