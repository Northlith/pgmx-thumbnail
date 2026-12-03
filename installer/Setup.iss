[Setup]
AppId={{8C3D6C77-939B-45DA-A19A-568C387D11E2}
AppName=PGMX Thumbnail Provider
AppVersion=1.0.0
AppPublisher=Northlith
DefaultDirName={autopf}\PGMX Thumbnail
DisableProgramGroupPage=yes
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=..\package
OutputBaseFilename=PGMX-Thumbnail-Setup
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
UninstallDisplayName=PGMX Thumbnail Provider
CloseApplications=yes

[Files]
Source: "..\build\Release\PgmxThumbnail.dll"; DestDir: "{app}"; Flags: ignoreversion restartreplace uninsrestartdelete

[Registry]
Root: HKLM64; Subkey: "SOFTWARE\Classes\CLSID\{{8C3D6C77-939B-45DA-A19A-568C387D11E2}"; ValueType: string; ValueData: "PGMX Thumbnail Provider"; Flags: uninsdeletekey
Root: HKLM64; Subkey: "SOFTWARE\Classes\CLSID\{{8C3D6C77-939B-45DA-A19A-568C387D11E2}\InprocServer32"; ValueType: string; ValueData: "{app}\PgmxThumbnail.dll"
Root: HKLM64; Subkey: "SOFTWARE\Classes\CLSID\{{8C3D6C77-939B-45DA-A19A-568C387D11E2}\InprocServer32"; ValueName: "ThreadingModel"; ValueType: string; ValueData: "Apartment"
Root: HKLM64; Subkey: "SOFTWARE\Classes\.pgmx\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{8C3D6C77-939B-45DA-A19A-568C387D11E2}"
Root: HKLM64; Subkey: "SOFTWARE\Classes\SystemFileAssociations\.pgmx\ShellEx\{{E357FCCD-A995-4576-B01F-234630154E96}"; ValueType: string; ValueData: "{{8C3D6C77-939B-45DA-A19A-568C387D11E2}"

[Code]
const
  Provider = '{8C3D6C77-939B-45DA-A19A-568C387D11E2}';
  Key1 = 'SOFTWARE\Classes\.pgmx\ShellEx\{E357FCCD-A995-4576-B01F-234630154E96}';
  Key2 = 'SOFTWARE\Classes\SystemFileAssociations\.pgmx\ShellEx\{E357FCCD-A995-4576-B01F-234630154E96}';

procedure SHChangeNotify(wEventId: Integer; uFlags: Cardinal; dwItem1, dwItem2: Integer);
  external 'SHChangeNotify@shell32.dll stdcall';

function Conflicts(Key: String): Boolean;
var V: String;
begin
  Result := False;
  if RegQueryStringValue(HKLM64, Key, '', V) then
    Result := (V <> '') and (CompareText(V, Provider) <> 0);
end;

function InitializeSetup(): Boolean;
begin
  Result := not (Conflicts(Key1) or Conflicts(Key2));
  if not Result then
    MsgBox('Another PGMX thumbnail provider is registered. Setup will not overwrite it.', mbError, MB_OK);
end;

procedure RemoveOwned(Key: String);
var V: String;
begin
  if RegQueryStringValue(HKLM64, Key, '', V) then
    if CompareText(V, Provider) = 0 then begin
      RegDeleteValue(HKLM64, Key, '');
      RegDeleteKeyIfEmpty(HKLM64, Key);
    end;
end;

procedure CurStepChanged(CurStep: TSetupStep);
begin
  if CurStep = ssPostInstall then SHChangeNotify($08000000, 0, 0, 0);
end;

procedure CurUninstallStepChanged(CurUninstallStep: TUninstallStep);
begin
  if CurUninstallStep = usUninstall then begin
    RemoveOwned(Key1);
    RemoveOwned(Key2);
  end;
  if CurUninstallStep = usPostUninstall then SHChangeNotify($08000000, 0, 0, 0);
end;
