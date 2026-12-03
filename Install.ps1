#Requires -RunAsAdministrator
$ErrorActionPreference = 'Stop'
if (-not [Environment]::Is64BitProcess) { throw 'Use 64-bit PowerShell.' }
$clsid = '{8C3D6C77-939B-45DA-A19A-568C387D11E2}'
$slot = '{E357FCCD-A995-4576-B01F-234630154E96}'
$dll = Join-Path $PSScriptRoot 'PgmxThumbnail.dll'
if (!(Test-Path $dll)) { $dll = Join-Path $PSScriptRoot 'build\Release\PgmxThumbnail.dll' }
if (!(Test-Path $dll)) { throw 'DLL missing. Download the build artifact first.' }
$root = 'Registry::HKEY_LOCAL_MACHINE\SOFTWARE\Classes'
$keys = @("$root\.pgmx\ShellEx\$slot", "$root\SystemFileAssociations\.pgmx\ShellEx\$slot")
foreach ($k in $keys) { if (Test-Path $k) { $v = (Get-Item $k).GetValue(''); if ($v -and $v -ne $clsid) { throw "Existing thumbnail provider: $k ($v). Nothing overwritten." } } }
$dest = Join-Path $env:ProgramFiles 'PGMX Thumbnail'
New-Item -ItemType Directory -Force $dest | Out-Null
Copy-Item $dll (Join-Path $dest 'PgmxThumbnail.dll') -Force
$c = "$root\CLSID\$clsid"
New-Item -Path $c -Force | Out-Null
Set-Item $c 'PGMX Thumbnail Provider'
New-Item -Path "$c\InprocServer32" -Force | Out-Null
Set-Item "$c\InprocServer32" (Join-Path $dest 'PgmxThumbnail.dll')
New-ItemProperty -Path "$c\InprocServer32" -Name ThreadingModel -Value Apartment -PropertyType String -Force | Out-Null
foreach ($k in $keys) { New-Item -Path $k -Force | Out-Null; Set-Item $k $clsid }
Add-Type -TypeDefinition 'using System.Runtime.InteropServices; public class PgmxNotify { [DllImport("shell32.dll")] public static extern void SHChangeNotify(int e, uint f, System.IntPtr a, System.IntPtr b); }'
[PgmxNotify]::SHChangeNotify(0x08000000,0,[IntPtr]::Zero,[IntPtr]::Zero)
Write-Host 'PGMX thumbnail provider installed.'
