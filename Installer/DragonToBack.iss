; Compilar con Inno Setup 6 DESPUÉS de scripts\compilar.bat
[Setup]
AppName=Dragon To Back
AppVersion=1.0.0
AppPublisher=Dragon Audio
DefaultDirName={autopf}\Dragon Audio\Dragon To Back
OutputBaseFilename=DRAGON TO BACK VST3 INSTALLER
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
PrivilegesRequired=admin
MinVersion=10.0

[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

; Carpeta de presets del usuario (el plugin también la crea al abrirse).
[Dirs]
Name: "{userappdata}\Dragon Audio\Dragon To Back\Presets"; Flags: uninsneveruninstall

[Files]
Source: "..\build\DragonToBack_artefacts\Release\VST3\Dragon To Back.vst3\*"; DestDir: "{commoncf64}\VST3\Dragon To Back.vst3"; Flags: recursesubdirs ignoreversion
Source: "..\build\DragonToBack_artefacts\Release\Standalone\Dragon To Back.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\README.md"; DestDir: "{app}"

[Icons]
Name: "{autoprograms}\Dragon To Back"; Filename: "{app}\Dragon To Back.exe"
