#Requires -RunAsAdministrator
$ErrorActionPreference = 'Stop'
$clsid = '{8C3D6C77-939B-45DA-A19A-568C387D11E2}'
$slot = '{E357FCCD-A995-4576-B01F-234630154E96}'
$root = 'Registry::HKEY_LOCAL_MACHINE\SOFTWARE\Classes'
foreach ($k in @("$root\.pgmx\ShellEx\$slot", "$root\SystemFileAssociations\.pgmx\ShellEx\$slot")) { if ((Test-Path $k) -and (Get-Item $k).GetValue('') -eq $clsid) { Remove-Item $k -Recurse } }
if (Test-Path "$root\CLSID\$clsid") { Remove-Item "$root\CLSID\$clsid" -Recurse }
Add-Type -TypeDefinition 'using System.Runtime.InteropServices; public class PgmxNotify { [DllImport("shell32.dll")] public static extern void SHChangeNotify(int e, uint f, System.IntPtr a, System.IntPtr b); }'
[PgmxNotify]::SHChangeNotify(0x08000000,0,[IntPtr]::Zero,[IntPtr]::Zero)
$dest = Join-Path $env:ProgramFiles 'PGMX Thumbnail'
if (Test-Path $dest) { try { Remove-Item $dest -Recurse -ErrorAction Stop } catch { Write-Warning "DLL in use. Remove $dest after reboot." } }
