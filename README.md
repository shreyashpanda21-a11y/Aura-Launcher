# Aura Farming Launcher

[![License: GPL v3](https://img.shields.io/badge/License-GPLv3-blue.svg)](LICENSE)
[![Build Status](https://github.com/shreyashpanda21-a11y/Launcher/actions/workflows/build.yml/badge.svg?branch=develop)](https://github.com/shreyashpanda21-a11y/Launcher/actions/workflows/build.yml)
[![Platform](https://img.shields.io/badge/Platform-Windows%20x64-0078D6.svg)](#installation)

A customized, rebranded Minecraft launcher forked from [PineconeMC (ElyPrismLauncher)](https://github.com/ElyPrismLauncher/Launcher) and [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher), focused on clean visual styling, portable Windows builds, and distraction-free instance management.

<!-- Uncomment and add a screenshot once your build is running:
![Aura Farming Launcher Preview](docs/screenshot.png)
-->

## Features

- **Isolated Instances:** Keep Minecraft versions, saves, configs, shaders, and mods completely separate.
- **Modloader & Mod Management:** Install and manage Fabric, Forge, NeoForge, Quilt, and browse mods or modpacks directly from Modrinth.
- **Portable by Default:** Extract and run from any folder without modifying system files.
- **Full Visual Customization:** Supports custom Qt themes (`themes/`), SVG icon packs (`iconthemes/`), and custom mascots (`catpacks/`).
- **Clean Interface:** Removed external news feeds and streamlined branding for a minimal desktop workflow.
- **Java Management:** Detect local JDKs or manage per-instance Java versions and JVM arguments.

## Installation (Windows x64)

1. Go to the **[Releases](https://github.com/shreyashpanda21-a11y/Launcher/releases)** page (or open the latest passing run under **[Actions](https://github.com/shreyashpanda21-a11y/Launcher/actions)** and scroll to **Artifacts**).
2. Download the Windows x64 Portable `.zip` archive (`Windows-MSVC` or `Windows-MinGW-w64`).
3. Extract the `.zip` into a clean folder (for example, `C:\AuraFarmingLauncher`).
4. Launch **`AuraFarmingLauncher.exe`**.

> **Windows SmartScreen:** Because community builds are not code-signed, Windows Defender SmartScreen may display an "Unrecognized app" prompt on first launch. Click **More info** → **Run anyway** to proceed.

## Customizing Themes & Icons

To apply custom styling in a portable build, place your packs inside the extracted launcher directory and enable them under **Settings → Appearance**:

- `themes/` — Custom QSS stylesheets and color palettes
- `iconthemes/` — Custom SVG toolbar and UI icon sets
- `catpacks/` — Custom background mascots

## Building from Source

### Cloud Build (GitHub Actions)

1. Fork this repository and enable **GitHub Actions** in the **Actions** tab.
2. Select the **Build** workflow and click **Run workflow** on the `develop` branch.
3. Download the compiled `.zip` from **Artifacts** once the Windows x64 job completes.

### Local Build Requirements

- **CMake** 3.25+
- **Qt** 6.8+ (`Core`, `Widgets`, `Concurrent`, `Network`, `Xml`, `NetworkAuth`, `OpenGL`)
- **C++20** compiler (MSVC or MinGW-w64)
- **Extra CMake Modules (ECM)**, **cmark**, **zlib**, **libarchive**, **libqrencode**, and **toml++**

## API Keys Notice

In accordance with third-party platform terms, upstream API keys (Microsoft, CurseForge, Ely.by) are omitted from this fork by default. To enable those integrations in your own builds, supply your own keys via CMake cache variables (`Launcher_MSA_CLIENT_ID`, `Launcher_CURSEFORGE_API_KEY`, `Launcher_ELY_CLIENT_ID`).

## Credits & Acknowledgments

Aura Farming Launcher is built upon the work of the open-source Minecraft launcher community:

- [ElyPrismLauncher / PineconeMC](https://github.com/ElyPrismLauncher/Launcher)
- [Prism Launcher](https://github.com/PrismLauncher/PrismLauncher)
- PolyMC & MultiMC Contributors

## License

This project is licensed under the **GNU General Public License v3.0 (GPL-3.0-only)** — see the [LICENSE](LICENSE) file for details.

---

*Not an official Minecraft product. Not approved by or associated with Mojang or Microsoft.*
