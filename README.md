<p align="center">
  <img src="docs/logo.png" alt="Aero Launcher" width="300">
</p>

<h1 align="center">Aero Launcher</h1>

<p align="center">
  A modern frosted-glass redesign of <a href="https://github.com/PrismLauncher/PrismLauncher">Prism Launcher</a>.
</p>

<p align="center">
  <a href="../../releases/latest">Download</a> ·
  <a href="CHANGELOG.md">Changelog</a> ·
  <a href="../../issues">Report a bug</a>
</p>

![Aero Launcher home screen](docs/screenshots/home.png)
<!-- Add: docs/screenshots/home.png, themes.png, manage-instance.png -->

## Overview

Aero Launcher is an **unofficial visual redesign of Prism Launcher 12.0.0**. It is still Prism Launcher underneath:
the same instance system, mod loaders, modpack support, account handling and Java management. The interface is what changed:
a cleaner layout, a frosted-glass look, selectable themes and smoother interactions.

## What the redesign changes

- **Frosted glass interface** across the main window, Manage Instance, Settings and every dialog, with smooth hover and panel animations.
- **Themes:** Ocean Blue (default), Forest, Violet Dusk, Sunset Amber and Graphite. Switch from the **Theme** button in the left rail; your choice is remembered.
- **One navigation rail** replaces the menu bar and top toolbar: Add, Folders, Accounts, Help, Menu, Theme and Settings.
- **Instance selection:** click an instance to select it and use the right panel (Launch, Edit, Folder, Export and more). Launch is the primary action.
- **Side panel extras:** 3D skin preview, cape picker and a friends list.
- **Consistent icons and buttons:** Tabler icon set and one minimalist button style.

## What stays the same

Instances, mods, resource packs, shader packs, worlds, servers, screenshots, settings, accounts and Java handling work as in Prism Launcher.

## Relationship to Prism Launcher

This project is a redesign built on the Prism Launcher source code and is not affiliated with or endorsed by the Prism Launcher project.
All credit for the launcher itself goes to the Prism Launcher, PolyMC and MultiMC contributors. A problem that also appears in
upstream Prism Launcher should be reported there.

## Download and install

1. Open the [latest release](../../releases/latest) and download `AeroLauncher-<version>-windows-x64.zip`.
2. Verify the checksum against `SHA256SUMS.txt`.
3. Extract the archive anywhere and run `AeroLauncher.exe`.

The binaries are not code-signed yet, so Windows SmartScreen may warn on first launch: choose **More info → Run anyway**.

Aero Launcher stores its data in `%APPDATA%\AeroLauncher`, separate from any Prism Launcher install. To reuse existing instances, point
**Settings → Launcher → Instance folder** to your old instances folder (back it up first).

## Tech stack

- C++20, Qt 6 (Widgets for the classic windows, Qt Quick/QML for the home screen)
- Prism Launcher 12.0.0 core, unchanged (instances, auth, mod platforms, Java handling)
- CMake, vcpkg, GitHub Actions (Windows x64 build)
- Tabler Icons (MIT)

## Building from source

The repository contains only the redesign. `apply.py` applies it to a pinned Prism Launcher checkout.

**GitHub Actions (recommended):** push to this repository; the workflow in `.github/workflows/build.yml` builds and uploads the `AeroLauncher-windows-x64` artifact.

**Locally (Windows, Visual Studio 2022 Build Tools, Qt 6.8+, CMake, Ninja, JDK 17):**

```bat
git clone https://github.com/PrismLauncher/PrismLauncher prism
cd prism
git checkout ca9f06ffbd768a261913b4b8791a84550c901584
git submodule update --init --recursive
python ..\apply.py .
cmake --preset default
cmake --build build --config Release
cmake --install build --config Release --prefix ..\AeroLauncher
windeployqt --release --qmldir launcher\ui\aero ..\AeroLauncher\prismlauncher.exe
```

## License and credits

- Licensed under **GPL-3.0**, the same as Prism Launcher. Source for every release is in this repository.
- A redesign of [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher), itself a fork of MultiMC. See `THIRD-PARTY-NOTICES.txt`.
- Icons: [Tabler Icons](https://github.com/tabler/tabler-icons) (MIT).
- Aero Launcher is not affiliated with or endorsed by the Prism Launcher project, Mojang Studios or Microsoft.
  *Minecraft* is a trademark of Mojang Studios.
