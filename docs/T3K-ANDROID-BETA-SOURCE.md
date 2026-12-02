# Android 1.0 source snapshot

This snapshot contains the native Tempest 3000 reconstruction, GPU renderer, Android frontend, import tools, tests and build dependencies. Game program/data and music must be imported from a user-supplied disc image. No disc, BIOS, asset pack, save data, signing keys, SDK or NDK is included.

## Build on Windows

Install JDK 21, CMake 3.24 or newer on PATH, and an Android SDK containing platform 35, build-tools 35.0.0, NDK 27.2.12479018 and CMake 3.22.1 (used for Ninja). SDL, Ogg, Vorbis and the widget source are included under third_party. Gradle downloads its wrapper distribution and Android plugin on the first build.

From the snapshot root in PowerShell:

```powershell
./tools/build_android.ps1 -Sdk C:/Android/sdk -JavaHome 'C:/Program Files/Java/jdk-21'
```

Output: android/app/build/outputs/apk/debug/app-debug.apk. This uses your local development signing identity; the archive contains no private signing material. Existing development installs signed by another identity cannot be updated with a different key.

The two-stage script builds native code with the installed CMake, then packages it with Gradle. Use this script rather than the older direct Gradle native-build fallback that requests SDK CMake 3.22.1.

## Import workflow

On a fresh installation, tap the import screen and choose a local disc image or Download from URL. The URL field starts empty and accepts direct HTTPS image URLs. No download source is bundled or remembered. Redirects remain HTTPS. Archives must be extracted before import; a direct image URL within a server-hosted archive is acceptable if the response itself is the image.

Download progress shows transferred MB and a progress bar when the server supplies a length. Back cancels the transfer; network reads/connects have a 15-second timeout. The existing importer extracts program/data and encodes music to Vorbis. The temporary download is removed after import, including failed imports; partial downloads are removed on cancellation/failure. Original locally selected files are never deleted. Downloads are not resumed after process termination.

## Controls and runtime

Slide joystick is the default when no direction preference exists; saved selections are preserved. Inside 10% horizontal travel, direction uses existing relative touch movement. Beyond that point, held movement ramps smoothly to the native full-stick speed at 25%. Buttons and Gestures are separate action modes. Gesture jump holds native jump input through takeoff and releases on landing. Controllers and touch can take over with meaningful input.

Enhanced mode selects 60 or 120 Hz internal updates from the supported display refresh. Original mode preserves authored cadence/effects. Native save slots, remembered progression, aspect handling, title geometry and launcher icon are retained in 1.0.

## Checks and scope

Version 1.0 (Preview 26 foundation): Android ARM64 build, package signature, 16 KiB alignment, ZIP integrity and native library equality checked. Seven native core suites pass. DiscDownloadTest checks HTTPS validation, exact and unknown-length copying, progress, cancellation, truncated transfer and empty responses. No third-party game image was downloaded for validation. Android system dialog/keyboard and actual network import still require handheld confirmation.

Run the Java transport checks:

```powershell
javac -d build-download-tests android/app/src/main/java/org/tempestcollection/t3k/DiscDownload.java tests/DiscDownloadTest.java
java -cp build-download-tests org.tempestcollection.t3k.DiscDownloadTest
```

Desktop native tests can be configured with CMake using TEMPEST_T3K_ONLY=ON, TEMPEST_T3K_REFERENCE_TESTS=ON and TEMPEST_T3K_TIMING_RESEARCH=ON. Some optional replay tests require separately supplied reference game data.

Dependency license notices remain in their source directories. This snapshot does not add a new blanket license to the collection or game reconstruction. Root README.md describes the wider collection; only the native T3K target and its dependencies are supplied here.

## Upstream acknowledgement

This is a fork of jedeyesniv-art’s Tempest Collection (https://github.com/jedeyesniv-art/Tempest-Collection), substantially based on our contributions to its native implementation and improvements. See README.md and CREDITS.md for the shared project lineage.

## Version 1.0 packaged APK

The distributed 1.0 APK uses the Gradle release variant (not debuggable), signed with the same existing local identity as the previews to preserve update compatibility. The source archive contains no keystore. The build script above produces a locally signed debug build for development; a distributor must retain their private signing identity for future updates. To build the unsigned release variant after the native build, repeat the Gradle packaging invocation with assembleRelease, then align and sign with the distributor’s retained key.
