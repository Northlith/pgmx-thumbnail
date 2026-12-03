$ErrorActionPreference = 'Stop'
Set-Location $PSScriptRoot
cmake -S . -B build -A x64
if ($LASTEXITCODE) { exit $LASTEXITCODE }
cmake --build build --config Release --target PgmxThumbnail
if ($LASTEXITCODE) { exit $LASTEXITCODE }
