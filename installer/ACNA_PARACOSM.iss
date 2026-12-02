; ACNA PARACOSM â€” Windows installer (Inno Setup 6)

#define MyAppName "ACNA PARACOSM"
#define MyAppVersion "0.1.0"
#define MyAppPublisher "ACNA Audio"
#define MyAppExeName "ACNA PARACOSM.exe"
#define BuildRoot "..\build\ACNA_PARACOSM_artefacts\Release"

[Setup]
WizardImageFile=..\Assets\acna-wizard.bmp
WizardSmallImageFile=..\Assets\acna-wizard-small.bmp
SetupIconFile=..\Assets\acna-audio.ico
AppId={{8F3B2A97-5E4C-4A1D-9A7E-7C2B1D4E6F01}
AppName={#MyAppName}
AppVersion={#MyAppVersion}
AppVerName={#MyAppName} {#MyAppVersion}
AppPublisher={#MyAppPublisher}
DefaultDirName={autopf}\{#MyAppPublisher}\{#MyAppName}
DefaultGroupName={#MyAppPublisher}
DisableProgramGroupPage=yes
OutputDir=..\dist
OutputBaseFilename=ACNA_PARACOSM_v{#MyAppVersion}_Setup
Compression=lzma2/max
SolidCompression=yes
WizardStyle=modern
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
UninstallDisplayIcon={app}\{#MyAppExeName}
CloseApplications=yes
SetupLogging=yes
VersionInfoVersion={#MyAppVersion}
VersionInfoCompany={#MyAppPublisher}
VersionInfoDescription={#MyAppName} installer
VersionInfoProductName={#MyAppName}

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "Create a &desktop shortcut"; GroupDescription: "Additional icons:"; Flags: unchecked

[Files]
Source: "{#BuildRoot}\Standalone\{#MyAppExeName}"; DestDir: "{app}"; Flags: ignoreversion
Source: "{#BuildRoot}\VST3\ACNA PARACOSM.vst3\*"; DestDir: "{commoncf}\VST3\ACNA PARACOSM.vst3"; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\README.md"; DestDir: "{app}"; DestName: "README.md"; Flags: ignoreversion
Source: "..\docs\UI_Gallery.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "..\docs\Palette.md"; DestDir: "{app}\docs"; Flags: ignoreversion
Source: "INSTALL.txt"; DestDir: "{app}"; Flags: ignoreversion

Source: "..\docs\*.docx"; DestDir: "{app}\docs"; Flags: ignoreversion skipifsourcedoesntexist
Source: "..\README.md"; DestDir: "{app}"; Flags: ignoreversion skipifsourcedoesntexist

[Icons]
Name: "{group}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"
Name: "{group}\Uninstall {#MyAppName}"; Filename: "{uninstallexe}"
Name: "{autodesktop}\{#MyAppName}"; Filename: "{app}\{#MyAppExeName}"; Tasks: desktopicon

[Run]
Filename: "{app}\{#MyAppExeName}"; Description: "Launch {#MyAppName}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
Type: filesandordirs; Name: "{commoncf}\VST3\ACNA PARACOSM.vst3"

