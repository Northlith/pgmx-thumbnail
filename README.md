# PGMX Thumbnail Provider

See your SCM Maestro CNC programs directly in Windows File Explorer, without opening Maestro.

PGMX Thumbnail Provider is a lightweight native Windows Shell extension by Northlith. It displays the preview image already embedded in each `.pgmx` file, without modifying the original CNC program.

[Download installer — GitHub Releases](https://github.com/Northlith/pgmx-thumbnail/releases) · [Build status](https://github.com/Northlith/pgmx-thumbnail/actions)

## Features

- Automatic thumbnails for PGMX files in Windows File Explorer.
- Supports embedded BMP and PNG images, including PNG images stored with a BMP extension.
- Recognizes different internal project names, even when the external PGMX file has been renamed.
- Preserves the original image aspect ratio.
- No separate application, background service or Maestro integration required.
- Original CNC files remain unchanged.

## Requirements

- Windows 10 or Windows 11, x64.
- Administrator rights for installation.
- Thumbnail previews enabled in File Explorer.

## Installation

1. Open [GitHub Releases](https://github.com/Northlith/pgmx-thumbnail/releases).
2. Download `PGMX-Thumbnail-Setup.exe` from release v1.0.0 or a newer release, once available.
3. Run the installer and follow the installation wizard.
4. Open a folder containing PGMX files and select medium, large or extra-large icons.

The installer is currently unsigned. Windows may show a SmartScreen warning. Only run installers obtained from the trusted project repository.

### Upgrading from a script-based installation

Uninstall the earlier version using its `Uninstall.ps1` script as administrator before running Setup. Restart Windows if the previous DLL remains in use.

### Uninstallation

Open Windows Settings > Apps > Installed apps (Apps & features on Windows 10), find **PGMX Thumbnail Provider**, and select **Uninstall**.

For older script-based installations, use the supplied `Uninstall.ps1` instead.

## Troubleshooting

If thumbnails do not appear:

- In File Explorer Options > View, make sure **Always show icons, never thumbnails** is disabled.
- Select a larger icon view.
- Clear the Windows thumbnail cache using Disk Cleanup, then reopen File Explorer.
- Restart Windows if a previous version of the DLL is still loaded.
- Check whether the PGMX file contains an embedded preview image.
- An existing thumbnail handler registered for the file's ProgID may take precedence. Setup refuses to overwrite a different provider registered in the registry locations it manages.

## How it works

The extension implements Windows' `IThumbnailProvider` and `IInitializeWithStream` interfaces. It reads the PGMX ZIP container, locates an internal `.bmp` entry regardless of its base name, extracts and validates the data, and decodes the embedded image using Windows Imaging Component (WIC). Windows handles thumbnail caching.

ZIP64 and encrypted ZIP archives are not supported. Files without a supported embedded preview cannot produce a thumbnail. The current implementation selects the first matching BMP entry.

## Building from source

Requirements: Visual Studio 2022 C++ tools, CMake, Git and (for the installer) Inno Setup 6.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target PgmxThumbnail
```

Alternatively, run `Build.ps1`. Compile `installer/Setup.iss` with Inno Setup after building the DLL to create the installer in `package/`.

GitHub Actions builds the x64 DLL and installer and uploads the package as a workflow artifact.

## Status

The thumbnail provider has been tested successfully in Windows File Explorer with multiple real Maestro PGMX files. The new graphical installer is pending independent Windows installation testing. The v1.0.0 release is published automatically after a successful release build.

## About

Developed by Northlith. This is an independent utility, not an official SCM product. No proprietary CNC sample files are included in this repository.
