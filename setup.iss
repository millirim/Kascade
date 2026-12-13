#define Version GetStringFileInfo("build\setup-files\Kascade.exe", "ProductVersion")
#define Home "https://github.com/millirim/Kascade"

[Setup]
AppId=millirim.Kascade
AppName=Kascade
AppVersion={#Version}
AppPublisher=millirim
AppPublisherURL={#Home}
AppSupportURL={#Home}/issues
AppUpdatesURL={#Home}/releases/latest
DefaultDirName={localappdata}\Programs\Kascade
PrivilegesRequired=lowest
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0.14393
DisableProgramGroupPage=yes
DisableDirPage=auto
SetupIconFile=build\Kascade-app.ico
UninstallDisplayIcon={app}\Kascade.exe
UninstallDisplayName=Kascade
WizardStyle=modern
OutputDir=dist
OutputBaseFilename=Kascade-Setup-x64
VersionInfoVersion={#Version}
VersionInfoDescription=Kascade Setup
Compression=lzma2
SolidCompression=yes
CloseApplications=no
RestartApplications=no
SetupMutex=millirim.Kascade.Setup
ChangesAssociations=no

[Languages]
Name: "en"; MessagesFile: "compiler:Default.isl"
Name: "ru"; MessagesFile: "compiler:Languages\Russian.isl"

[CustomMessages]
en.Launch=Open Kascade settings
ru.Launch=Открыть настройки Kascade
en.CloseFirst=Save any changes and exit Kascade from its tray menu, then try again.
ru.CloseFirst=Сохраните изменения и закройте Kascade через меню в трее, затем повторите попытку.
en.StartAtLogin=Start Kascade when I sign in to Windows
ru.StartAtLogin=Запускать Kascade при входе в Windows
[Tasks]
Name: "startup"; Description: "{cm:StartAtLogin}"; Flags: unchecked
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; Flags: unchecked

[Files]
Source: "build\setup-files\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs

[Icons]
Name: "{userstartup}\Kascade"; Filename: "{app}\Kascade.exe"; WorkingDir: "{app}"; Tasks: startup
Name: "{userprograms}\Kascade"; Filename: "{app}\Kascade.exe"; Parameters: "--settings"; WorkingDir: "{app}"
Name: "{userdesktop}\Kascade"; Filename: "{app}\Kascade.exe"; Parameters: "--settings"; WorkingDir: "{app}"; Tasks: desktopicon

[Run]
Filename: "{app}\Kascade.exe"; Flags: nowait; Check: IsAppUpdate
Filename: "{app}\Kascade.exe"; Parameters: "--settings"; Description: "{cm:Launch}"; Flags: postinstall nowait skipifsilent

[Code]
function IsAppUpdate: Boolean;
begin
  Result := WizardSilent and (ExpandConstant('{param:KASCADEUPDATE|0}') = '1');
end;

function WindowFor(ClassName, Caption: String): HWND;
  external 'FindWindowW@user32.dll stdcall';
function WindowPID(Wnd: HWND; var PID: Cardinal): Cardinal;
  external 'GetWindowThreadProcessId@user32.dll stdcall';
function ProcessHandle(Access: Cardinal; Inherit: Boolean; PID: Cardinal): THandle;
  external 'OpenProcess@kernel32.dll stdcall';
function ProcessImage(Process: THandle; Flags: Cardinal; Buffer: String; var Size: Cardinal): Boolean;
  external 'QueryFullProcessImageNameW@kernel32.dll stdcall';
function WaitProcess(Process: THandle; Timeout: Cardinal): Cardinal;
  external 'WaitForSingleObject@kernel32.dll stdcall';
function ReleaseHandle(Process: THandle): Boolean;
  external 'CloseHandle@kernel32.dll stdcall';
function TopWindow(Wnd: HWND): HWND;
  external 'GetTopWindow@user32.dll stdcall';
function NextWindow(Wnd: HWND; Cmd: Cardinal): HWND;
  external 'GetWindow@user32.dll stdcall';
function Visible(Wnd: HWND): Boolean;
  external 'IsWindowVisible@user32.dll stdcall';
function HasVisibleWindow(PID: Cardinal): Boolean;
var W: HWND;
    Owner: Cardinal;
begin
  Result := False;
  W := TopWindow(0);
  while W <> 0 do begin
    WindowPID(W, Owner);
    if (Owner = PID) and Visible(W) then begin
      Result := True;
      Exit;
    end;
    W := NextWindow(W, 2);
  end;
end;

function CloseInstalledCopy: Boolean;
var W: HWND;
    PID, Size: Cardinal;
    H: THandle;
    Path: String;
begin
  Result := True;
  W := WindowFor('KDE.BreezeShake.Window.1', 'Breeze Shake');
  if W = 0 then Exit;
  Result := False;
  WindowPID(W, PID);
  H := ProcessHandle($101000, False, PID);
  if H = 0 then Exit;
  try
    Size := 32768;
    SetLength(Path, Size);
    if not ProcessImage(H, 0, Path, Size) then Exit;
    SetLength(Path, Size);
    if CompareText(Path, ExpandConstant('{app}\Kascade.exe')) <> 0 then begin
      Result := IsUninstaller;
      Exit;
    end;
    if HasVisibleWindow(PID) then Exit;
    PostMessage(W, $0010, 0, 0);
    Result := WaitProcess(H, 5000) = 0;
  finally
    ReleaseHandle(H);
  end;
end;

function PrepareToInstall(var NeedsRestart: Boolean): String;
begin
  Result := '';
  if not CloseInstalledCopy then Result := CustomMessage('CloseFirst');
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then begin
    if not CloseInstalledCopy then begin
      SuppressibleMsgBox(CustomMessage('CloseFirst'), mbError, MB_OK, IDOK);
      Abort;
    end;
  end;
end;
