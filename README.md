# PGMX Thumbnail Provider
Windows 10/11 x64 Explorer thumbnail extension for PGMX CNC files. Reads the embedded Progetto.bmp (PNG or BMP) without modifying the original. No CNC sample is included.

## Install
Download the Windows x64 artifact from a successful GitHub Actions run. Extract it, open 64-bit PowerShell as administrator in the extracted folder and run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Install.ps1`. Enable thumbnails in Explorer and choose medium or large icons. Test with a new copy of a PGMX file if cached icons persist.

## Remove
Run `powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\Uninstall.ps1` as administrator.

## Build
Visual Studio 2022 C++ tools, CMake and Git are required. Run `cmake -S . -B build -A x64` and `cmake --build build --config Release --target PgmxThumbnail`.

## Status
Initial implementation, unsigned DLL; Windows Explorer integration has not yet been tested. ZIP64 and encrypted ZIP archives are unsupported. An existing handler registered under a specific ProgID may take precedence.
