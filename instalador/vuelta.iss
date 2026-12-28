; Se compila con Inno Setup, después de compilar.cmd:  ISCC.exe instalador\vuelta.iss

#define Version "1.1.0"
#define Pagina "https://github.com/VictorrrCMD/Vuelta"

[Setup]
AppId={{7C1E5B0A-3D64-4F0B-9C57-2A8B6E91D4F3}
AppName=Vuelta
AppVersion={#Version}
AppVerName=Vuelta {#Version}
AppPublisher=VictorrrCMD
AppPublisherURL={#Pagina}
AppSupportURL={#Pagina}/issues
AppUpdatesURL={#Pagina}/releases
VersionInfoVersion={#Version}

; Por usuario: no pide permisos de administrador.
PrivilegesRequired=lowest
DefaultDirName={autopf}\Vuelta
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.17763

DisableWelcomePage=yes
DisableDirPage=yes
DisableProgramGroupPage=yes
WizardStyle=modern dynamic
WizardSmallImageFile=logo.png
WizardSmallImageFileDynamicDark=logo.png
SetupIconFile=..\src\vuelta.ico
UninstallDisplayIcon={app}\Vuelta.exe
UninstallDisplayName=Vuelta

Compression=lzma2/max
SolidCompression=yes
CloseApplications=no
OutputDir=..\dist
OutputBaseFilename=Vuelta-Instalador

[Languages]
Name: "es"; MessagesFile: "compiler:Languages\Spanish.isl"

[Files]
Source: "..\Vuelta.exe"; DestDir: "{app}"; Flags: ignoreversion

[Icons]
Name: "{autoprograms}\Vuelta"; Filename: "{app}\Vuelta.exe"

; Los valores los crea la app. Aquí solo se declaran para borrarlos al desinstalar.
[Registry]
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Run"; ValueType: none; ValueName: "Vuelta"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Microsoft\Windows\CurrentVersion\Explorer\StartupApproved\Run"; ValueType: none; ValueName: "Vuelta"; Flags: uninsdeletevalue
Root: HKCU; Subkey: "Software\Vuelta"; ValueType: none; Flags: uninsdeletekey

[Run]
Filename: "{app}\Vuelta.exe"; Description: "Abrir Vuelta"; Flags: nowait postinstall skipifsilent

[Code]
const
  WM_COMMAND = $0111;
  ID_SALIR = 104;

procedure CerrarVuelta;
var
  Ventana: HWND;
  I, Codigo: Integer;
begin
  Ventana := FindWindowByClassName('VueltaVentana');
  if Ventana = 0 then
    Exit;
  PostMessage(Ventana, WM_COMMAND, ID_SALIR, 0);
  for I := 1 to 20 do
  begin
    Sleep(100);
    if FindWindowByClassName('VueltaVentana') = 0 then
    begin
      Sleep(200);
      Exit;
    end;
  end;
  Exec(ExpandConstant('{sys}\taskkill.exe'), '/im Vuelta.exe /f', '', SW_HIDE, ewWaitUntilTerminated, Codigo);
  Sleep(300);
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  CerrarVuelta;
  Result := '';
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then
    CerrarVuelta;
end;
