# Tempest 3000 for Android v.0

[Project repository](https://github.com/Frogacuda/Tempest-3000-Android-Native)

A standalone native Android port of the Tempest 3000 reconstruction from a PC port created together with jedeyesniv for his [Tempest Collection](https://github.com/jedeyesniv-art/Tempest-Collection). 

It allows for both faithful reproduction of the original game and enhanced frame rates, resolution, and sharpness. 

It differs from its parent fork in a few ways:
-Additional optimization for low-end mobile chipsets
-Support for 60Hz or 120Hz, detected based on availability, to ease the burden on lower-end chipsets
-Replaces the original wrapper for a vector-based Android-native that leverages the interface layer build for my OpenMinotaur project.

As a result, this has been successfully tested to run full speed on a MediaTek Helio G90T, the lowest end target I have to test on, so I believe it's fairly light. 

## Features

- Native gameplay and GPU rendering, with Original and display-matched 60/120 Hz modes.
- Expanded aspect-ratio support, adjusted temporal effects and precise geometry.
- Controller support and configurable touch controls, including Slide joystick movement and optional gesture actions.
- Five native save slots and remembered furthest-level progression.
- Android vector menus, automatic landscape/fullscreen handling and Vorbis music import.
- Local disc-image import or a blank, user-supplied HTTPS download URL with progress and automatic cleanup.

The gameâ€™s program, data and music are supplied by the userâ€™s disc image; they are not distributed with this project. This is an unofficial community project, not an official Llamasoft release.

## Build and source package

See [Android build instructions](docs/T3K-ANDROID-BETA-SOURCE.md). The packaged source includes SDL, Ogg, Vorbis and the OpenMinotaur widget dependencies. The SDK, NDK, Java toolchain and private signing keys are not included.

Version 1.0 promotes the tested Preview 26 foundation without changing gameplay. Existing app data and settings remain compatible when installed with the same signing identity.

## Acknowledgements

- **Jeff Minter / Llamasoft** â€” the original Tempest 3000 game.
- **jedeyesniv-art** â€” [Tempest Collection](https://github.com/jedeyesniv-art/Tempest-Collection), the upstream project and the renderer/collection foundation used by this fork.
- **Our contributions to Tempest Collection** â€” native game reconstruction, high-framerate simulation and effect adaptation, renderer fidelity and performance work, controls and integration improvements that form much of this forkâ€™s foundation.
- **Nuance / NuanceResurrection contributors** â€” reference emulation and platform research used in reconstruction and validation.
- **SDL, Xiph.org and OpenMinotaur contributors** â€” platform, audio and vector-interface dependencies.

See [credits and provenance](CREDITS.md), dependency notices under `third_party`, and the [preserved upstream README](docs/TEMPEST-COLLECTION-UPSTREAM-README.md). Existing notices and licenses are retained; this fork does not assign a new blanket license to upstream code or the original game.
