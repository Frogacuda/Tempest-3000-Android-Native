# Tempest 3000 for Android v1.0

[Project repository](https://github.com/Frogacuda/Tempest-3000-Android-Native)

A standalone native Android port of Tempest 3000 from a PC port created together with jedeyesniv-art for his [Tempest Collection](https://github.com/jedeyesniv-art/Tempest-Collection). 

It allows for both faithful reproduction of the original game and enhanced frame rates, resolution, and sharpness. 

It differs from its parent fork in a few ways:
- Shaders are ported to Vulkan from original DirectX implementation.
- Additional optimization for low-end mobile chipsets based on performance profiling. These changes are largely not useful in the PC parent. 
- Touch controls have been added, with multiple options available. Controller support remains intact, and the game can hot-swap automatically based on most recent input. 
- Support for 60Hz or 120Hz, detected based on availability, to ease the burden on lower-end chipsets
- Replaces the original wrapper for a vector-based Android-native wrapper that leverages the interface layer build for my OpenMinotaur project.

As a result, this has been successfully tested to run full speed on a MediaTek Helio G90T, the lowest end target I have to test on, so I believe it's fairly light. 

## Features

- Native gameplay and GPU rendering, with Original and display-matched 60/120 Hz modes.
- Expanded aspect-ratio support, adjusted temporal effects and precise geometry.
- Controller support and configurable touch controls, including Slide joystick movement and optional gesture actions.
- Five native save slots and remembered furthest-level progression.
- Android vector menus, automatic landscape/fullscreen handling and Vorbis music import.
- Local disc-image import or a blank, user-supplied HTTPS download URL with progress and automatic cleanup.

The game's program, data and music are supplied by the user's disc image; they are not distributed with this project. This is an unofficial community project, not an official Llamasoft or Atari release.

## Development

This was a very interesting/complicated title to try to modernize, particularly in terms of framerate. Its gameplay logic is hardcoded to the frame step, which isn't altogether unusual for older games, but it's particularly thorny in this game for a few reasons. First, while most games coded this way actually run at a stable framerate most of the time, Tempest 3000 almost never hits its target framerate. This means that it is, in essence, designed to run in a perpetual state of slowdown, and a highly variable one, at that. This means that gameplay speed has to be estimated based on what's happening on-screen. Rather than attempt to perfectly reproduce gameplay speed based on the amount of rendering burden, I found it more productive to establish average performance for things like gameplay, transitions, menus, and effects based on performance profiling, allowing the game to have some consistency of feel that the original lacked. 

Gameplay logic can be moved to smaller, more frequent increments to produce a higher framerate, but this creates a lot of problems because this game relies so heavily on framebuffer effects; in layman's terms, this means each frame uses the previous frame as part of its effects, and when those frames get closer together, it changes the look of the game. So these effects had to be refactored as well, accumulation weakened and expanded, and other effects either moved to smaller increments or incremented less frequently until the results more closely matched. There is no way to get a pixel-exact match with a higher framerate due to the nature of these effects, but we can at least match the amount of travel, speed, etc, and make them sync up pretty well. 

## Build and source package

See [Android build instructions](docs/T3K-ANDROID-BETA-SOURCE.md). The packaged source includes SDL, Ogg, Vorbis and the OpenMinotaur widget dependencies. The SDK, NDK, Java toolchain and private signing keys are not included.

Version 1.0 promotes the tested Preview 26 foundation without changing gameplay. Existing app data and settings remain compatible when installed with the same signing identity.

## Acknowledgements

- **Jeff Minter / Llamasoft** the original Tempest 3000 game.
- **jedeyesniv-art** [Tempest Collection](https://github.com/jedeyesniv-art/Tempest-Collection), the upstream project and the renderer/collection foundation used by this fork.
- **Nuance / NuanceResurrection contributors** reference emulation and platform research used in reverse engineering, reconstruction, and validation.
- **SDL, Xiph.org** platform and audio dependencies.

See [credits and provenance](CREDITS.md), dependency notices under `third_party`, and the [preserved upstream README](docs/TEMPEST-COLLECTION-UPSTREAM-README.md). Existing notices and licenses are retained; this fork does not assign a new blanket license to upstream code or the original game.
