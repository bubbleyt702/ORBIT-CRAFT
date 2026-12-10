# ORBIT CRAFT

ORBIT CRAFT is an experimental native PlayStation 4 launcher/runtime project whose long-term goal is to run **Minecraft: Java Edition 1.8.9** locally on a jailbroken PS4.

This is not a Bedrock port, browser clone, remote-play client, or Linux desktop wrapper. The project is being developed as native PS4 homebrew, with a Java runtime and graphics compatibility layer investigated as separate components.

## Current status

**v0.8 development — Java 8 runtime foundation added.** The app creates a dedicated Java 8 runtime location, writes runtime metadata and a small `Hello.java` test program, and checks whether an externally supplied Orbis Java 8 runtime is present. It does not bundle a Java VM or execute Java bytecode yet; a compatible PS4 OpenJDK 8 port is still required.

The first engineering target is a reproducible OpenOrbis-based native build. The initial app is a minimal SDL2-based PS4 startup shell using the same OpenOrbis + SDL2 build and packaging pattern as the working PS4 Calculator project. This is only the native app foundation; it does not prove that a Java VM, LWJGL, or Minecraft can run.

## Target platform

- Console: PlayStation 4 (initial hardware testing: PS4 Slim)
- Build system: GitHub Actions
- Native toolchain: OpenOrbis PS4 Toolchain
- Initial game target: Minecraft Java Edition 1.8.9
- Initial runtime goal: offline single-player with a persistent local profile

## Data layout

The launcher will use a Minecraft-like directory layout under `/data/ORBIT_CRAFT/`:

```text
/data/ORBIT_CRAFT/
├── assets/
├── libraries/
├── versions/
└── instance/
    └── 1.8.9/
        ├── mods/
        ├── config/
        ├── saves/
        ├── resourcepacks/
        ├── shaderpacks/
        ├── screenshots/
        ├── logs/
        ├── crash-reports/
        ├── options.txt
        └── instance.json
```

Each Minecraft version gets its own isolated instance directory. Shared game assets and libraries stay at the root. Worlds, mods, settings, resource packs, and logs remain per-instance.

## Build

Pushes to `main` and manual workflow runs use GitHub Actions with OpenOrbis Toolchain v0.5.4 and the SDL2 PS4 port v1.0. The workflow follows the proven PS4 Calculator structure: native compilation, `create-fself`, SFO generation, GP4 creation, PKG build, package validation, artifact upload, and automatic GitHub Release publishing.

The workflow builds and validates the PKG, uploads an artifact, and publishes sequential releases. A successful Actions run confirms packaging only; each new version still requires installation and testing on the PS4.

## Milestones

| Version | Target / status |
|---|---|
| v0.1 | Native PS4 app foundation |
| v0.2 | Launcher shell and navigation |
| v0.3 | Initial instance-folder setup |
| v0.4 | Corrected and PS4-verified data-folder creation |
| v0.5–v0.7 | Launcher and graphics groundwork; no Java VM execution |
| v0.8 | Java 8 runtime directory, metadata, version detection, and Hello.java test source |
| v0.9 | Integrate a compatible Orbis Java 8 VM and execute the Java test on PS4 |
| v1.0 | Playable Minecraft Java 1.8.9 single-player, only after runtime and graphics compatibility are proven |
| v1.1+ | Controller, mod management, and performance work |

Milestones are goals, not compatibility claims. A successful native PKG build proves packaging only. A Java runtime is considered working only after a Java 8 VM starts on the console and runs the test program successfully.

## Licensing and game files

The ORBIT CRAFT source is MIT-licensed. Minecraft is proprietary software: this repository will not redistribute Minecraft game JARs, assets, or other copyrighted game files. Users must supply game files they are legally entitled to use.

## Important technical risks

The largest unknowns are a compatible Java runtime for Orbis, native library compatibility, and adapting Minecraft's legacy LWJGL/OpenGL expectations to a PS4 graphics/input backend. A desktop Java launcher or desktop LWJGL library cannot simply be copied to the console.
