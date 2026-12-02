# Native Tempest 3000 — Android development preview

This is an Android host for the same reconstructed game used by jedeyesniv-art's collection.
The Windows stable revision 3 and its handoff packages are unchanged. This is a
first device-testing build, not a validated Android stable release.

## Implemented

- ARM64 Android 9+ application, SDL 3.4.16 GPU renderer using Vulkan/SPIR-V.
- All eleven native game shaders compiled/validated; Direct3D path retained on
  Windows. Android excludes CRT source, shader resources and processing.
- OpenMinotaur's CPU WidgetML runtime and vector fonts, with an SDL presenter
  for vector paths, text and rectangles. No GL context or Minotaur game host.
- Back/gesture Back and gamepad Back open a paused options overlay. Includes
  experience, sharp beams, touch style, enabled input sources, gain, curve,
  volume, restart and exit. No timing, resolution, aspect or fullscreen menu.
- Automatic drawable aspect/resolution. Enhanced requests 120 if a matching
  high-refresh display mode is advertised, otherwise 60. Android controls the
  final granted mode; actual device/VRR behaviour is not yet measured.
- Original selects authored full ticks, standard beams and original web
  precision. It retains the agreed scene pacing rather than reproducing exact
  hardware slowdown. Changing Experience restarts the current run.
- Touch/controller handover uses meaningful input, ignoring stick noise. Losing
  focus, changing styles or disabling a source cancels its held actions. A
  sliding finger can regain control without lifting; previous held buttons do
  not resume accidentally. Controller Back remains usable to reopen options.

## Touch styles

Left two-thirds: relative horizontal sliding through the existing rotor path.

Buttons (default): compact circular Fire, Jump and Zap buttons clustered at the
lower right. Drawing and circular hit tests share one layout across aspect ratios;
blank areas on the right are not buttons. Multiple action fingers are supported.

Gestures: no overlays. Hold anywhere in the right third to hold fire; release
stops firing. Swipe upward to jump while continuing to fire. Double-tap to zap;
the second touch fires continuously and triggers the zapper once. Very short
taps between input polls still fire once. Double-tap window is 300 ms.

Touch and controller gameplay can each be disabled. Touch cannot be disabled
unless a gamepad is present, and is restored if the last gamepad disconnects.

## Import and audio

On first launch, select the owned ISO/MDF/IMG/NUZ or an existing .t3kpack through
the Android picker. MDF/IMG support is the original 2048-byte-sector DVD layout.
The importer reads the provider's seekable file descriptor and installs a private
asset pack only after verification. It does not delete or retain a separate copy
of the source disc. Providers exposing only a non-seekable stream are not supported.

The pack contains three named original data files with an indexed segment view:
program/sample data are lossless; nineteen music tracks are Vorbis. Logical track
IDs and their original table remain unchanged even though storage segments are
sorted physically. Existing NUZ/pack Vorbis streams are reused byte-for-byte.
Raw PCM imports use Vorbis quality 0.8, matching the existing libsndfile compression
level 0.2 baseline. This is not a new lower audio-quality preset.

Program/sample bytes and every track's first/last sector are verified before an
atomic install. Failure/cancellation leaves an existing installed pack intact.
Runtime still uses the validated native media completion/audio scheduling and
decodes Vorbis to its sample buffers. Direct mixing from compressed tracks is a
possible later optimization, not claimed as part of this checkpoint.

Full owned-disc import: 189,339,126 bytes. No disc, BIOS, original data, private
settings or saves are included in the APK or source handoff.

## Verification and remaining device checks

Passed: ARM64 Release native build; SPIR-V validation; five core suites including
touch/gesture arbitration; GPU suites on actual Windows Vulkan and Direct3D12;
WidgetML/vector preview with Back routing; raw import; byte-identical NUZ and pack
Vorbis reuse on a nineteen-short-track fixture; cancelled/truncated import handling;
full original-disc import; 3,000 gameplay updates of Web 9 combat from that pack
through Vulkan; Original and 60Hz course checks from the same pack.

Native libraries use 16 KiB load-segment alignment. APK signature/alignment and
archive contents are checked at packaging. Development APK uses a debug key.

No Android device was attached during implementation. Still required: actual
boot/import, Android file-provider behaviour, gesture feel, gamepad mappings,
cutout/safe-area placement, real refresh selection, audio interruptions, surface
recreation, background/resume and sustained on-device rendering. Backgrounding
pauses game/audio; OS process death currently starts a fresh run. No automatic
mid-run recovery archive is implemented.

## Building on Windows

Requires Android SDK 35, NDK 27.2.12479018, SDK CMake 3.22.1, JDK 21 and Gradle
8.12 (wrapper included), plus the SDL 3.4.16 source directory. Run:

    powershell -File tools/build_android.ps1 -Sdk PATH -JavaHome PATH -SdlDir PATH

Output: android/app/build/outputs/apk/debug/app-debug.apk. The script builds
ARM64 Release libraries, strips distributable copies, then assembles the APK.
Source Vulkan headers can be regenerated with tools/build_spirv.py and the NDK's
shader-tools directory. No shader compiler is required for an ordinary app build.

Imported widget source hashes and notices are in third_party/openminotaur_widgets.
Official Xiph Ogg/Vorbis sources and retained licences are vendored for native
PCM import. Corresponding notices are embedded in APK assets/notices/.

## Preview 3 import corrections

The unrestricted picker is retained; the initial apparent failure of Preview 2
was an update/install issue. Selection then reached the importer and reported
missing program/data. The importer now accepts images without NUON.N16, which
is auxiliary and never opened by the native runtime. Packs contain two or three
named files accordingly; existing three-file packs remain readable. Android
grants are consumed through duplicated descriptors rather than /proc pathname
reopening. Descriptor-backed Vorbis decoding uses retained encoded memory when
needed. Raw-sector detection validates the volume and root directory before
selecting a stride/origin. Five layout fixtures produce identical normalized
packs, descriptor/path PCM samples agree, and a complete no-N16 pack passed
3000 gameplay updates. Specific device/MDF confirmation remains pending.

## Preview 4 focus and touch changes

User confirmed import/gameplay in Preview 3, then reported blackout on focus loss
and lock/resume. Vulkan windows now explicitly use externally managed graphics
so SDL Android does not attempt EGL context restoration. Presentation is gated
on focus/foreground/native-surface readiness; return recreates only the window
swapchain/surface. Device, shaders and feedback histories are retained. UI drawing
resets the window render target and screen state. Twelve Vulkan recovery cycles
verify exact menu pixels and unchanged feedback/device. Actual device confirmation
is pending. Touch baseline is 4x stronger; independent touch/stick gain sliders
preserve the prior multiplier through a one-time migration.

## Preview 5 held gesture fire

Gesture fire now uses the native held-button contract from touch-down until
release, including during upward swipes. Cancellation, mode changes and controller
handover clear held actions. Tests cover 360 consecutive held samples, release,
quick taps, swipe/fire combinations, double-tap zap, multitouch and cancellation.
ARM64 packaging and all five core test suites passed.

## Preview 6 touch sensitivity

Touch movement baseline doubled again, from 1440 to 2880 rotor counts per
normalized viewport width. Both touch styles use this baseline. Existing touch
gain settings are retained; controller sensitivity is unchanged.

## Preview 7 interface and orientation

Android text uses the existing neon-hud monoline vector font. The pause and
import headers share an independently drawn angular TEMPEST foreground over an
oversized 3000 backdrop, following the game title composition. Vector stroke
brightness is .55 and width scale .70, guided by OpenMinotaur BeamAppearance
defaults; rectangle backgrounds and progress fills retain their own opacity.

The main pause menu contains Resume, Graphics, Controls, Restart and Exit.
Graphics contains Experience and Sharp beams; Controls contains the touch and
controller toggles, touch style, both sensitivity settings and stick curve.
Volume is omitted. Back/B returns to main from a submenu and resumes from main.
The shared circular button drawing/hit layout is 1.5 times its previous size,
including label sizes. Buttons remain inside the right third without overlap at
4:3, 16:9 and 21:9.

The manifest uses fixed landscape. TempestActivity also overrides SDL's
setOrientationBis requests so window creation/resizing cannot reinstate sensor
orientation. This applies to both the importer and game; Android's global
rotation preference is not changed. Actual phone orientation testing remains
pending. ARM64/Java packaging, submenu interaction, five core suites and twelve
Vulkan display recovery cycles passed.

## Preview 8 spike descent optimization

History transport and temporal integration now share one GPU pass. Hidden fine
samples skip final RGB output conversion while retaining every feedback update.
See [the profiling and validation report](T3K-ANDROID-SPIKE-EFFECTS.md). The UI,
controls, resolution and effect pacing retain Preview 7 behaviour. Actual Pocket
Air Mini performance confirmation is pending.

## Preview 9 optional on-device capture

Graphics now includes Start/Stop performance capture and Save performance report.
Recording is off by default and uses a bounded in-memory recent-history ring.
See [capture instructions and validation](T3K-ANDROID-PERFORMANCE-CAPTURE.md).
This build retains Preview 8 rendering and adds diagnostics for the remaining
death, approach and spike-descent slowdowns on the Pocket Air Mini.

## Preview 10 original title wordmark

The hand-drawn TEMPEST approximation has been removed. `title_logo.h` follows
scene 0 template 31 through the original draw-source record and decodes its
bounded vector stream from the already-loaded NUON.RUN system bank. All 11
paths / 40 vertices / 29 segments retain their authored geometry. The UI fits
them uniformly to the header, without added slant or per-letter spacing.
No extra disc reads or boot-image allocation are introduced, and artwork is
not included in the APK. Invalid/unavailable data selects plain vector text.
The subdued 3000 background remains UI monoline text: the in-game 3000 is a
separate glowing-number layer rather than part of this wordmark stream.

The original imported stream was decoded and rendered in the desktop Vulkan UI
preview; truncated memory and unsupported commands reject safely. All six core
suites pass, and Android ARM64/Java package/signature/alignment checks pass.
Preview 9's optional performance recorder is retained.

## Preview 11 Android immersive fullscreen

A handheld on Android 13 showed persistent system bars (including its home
pill) around both gameplay and the options overlay. TempestActivity now uses
WindowInsetsController on API 30+ to hide systemBars with transient swipe
behaviour, and setDecorFitsSystemWindows(false) to avoid reserved strips.
Status/navigation contrast enforcement is disabled; fullscreen flags and display
cutout policy are applied explicitly. API 28/29 retain legacy immersive flags.
Creation/resume/focus callbacks post a coalesced fullscreen restore on the UI
thread, and late SDL FORCE_NOT_FULLSCREEN attribute changes trigger a restore.
No insets listener is replaced; SDL's surface/inset and Vulkan recovery handling
remain responsible for actual size changes. Landscape policy is retained.

The Android SDK/Java and ARM64 builds, APK signature, 16 KiB alignment, CRC and
native-library equality checks pass. The Android 13 device and the previously
working Android 11/16 devices still need runtime confirmation. No gameplay or
renderer changes were made for this fix.

API guidance: [Android immersive mode](https://developer.android.com/develop/ui/views/layout/immersive)
and [WindowInsetsController](https://developer.android.com/reference/android/view/WindowInsetsController).

## Preview 12 presentation scheduling

The first handheld capture identified presentation-heavy descent/approach
slowdown and a missed-deadline scheduling defect. The scheduler now drops missed
display opportunities while retaining required simulation/feedback updates.
See [capture analysis and validation](T3K-ANDROID-PRESENTATION-SCHEDULING.md).
Actual handheld improvement is pending a second capture; fullscreen, original
wordmark, input and effect-quality settings remain as in Preview 11.

## Preview 13 effect optimization test

Graphics adds Effect optimizations On/Off for direct comparison. Both paths use
the same resolution, floating-point targets and effect timing. See the
[implementation and validation report](T3K-ANDROID-EFFECT-OPTIMIZATION.md).
Reduced-precision rendering is deferred. Actual handheld gains remain to be
measured; all earlier fullscreen, title, input and scheduler fixes remain.

## Preview 14 Vulkan uniform compatibility correction

Preview 13's temporal block was 96+4096=4192 bytes, beyond SDL Vulkan's
MAX_UBO_SECTION_SIZE=4096 descriptor binding range. The oversized block was
confirmed by reflecting the shipped APK's embedded SPIR-V. Two (gain,power)
entries now share each float4, giving 96+2048=2144 bytes. A C++ static_assert
checks payload size; tools/spirv_uniform_budget.py reflects native compiled
blocks, and tools/build_spirv.py calls its check during generation. All packaged
blocks fit the range (largest is the existing 4096-byte vector block).

Seven core suites, Vulkan full/effect comparisons and D3D12 effect comparisons
pass. ARM64/Java, signature, alignment, CRC and library checks pass. This fixes
a definite API-contract violation and a likely source of the reported freeze;
handheld startup confirmation is still required. Quality/settings are unchanged.

## Preview 15 recovery baseline

Preview 14 still showed one green dot with touch overlays on the handheld.
The uniform overflow was a real defect but did not establish the freeze's cause.
Preview 15 restores the production rendering and presentation paths from Preview
11: old temporal/vector shader source and bytecode, 96-byte temporal parameters,
original vector submission/coverage, and original display scheduling. All eleven
native SPIR-V modules in the actual APK match Preview 11 byte-for-byte.
The experimental optimization toggle is removed; its saved setting is ignored.
The newer late-update presentation policy could indefinitely suppress output
when a device could not catch up, and is retired along with its production test
target. Experimental research records are retained separately for investigation.

Fullscreen, title, controls and optional performance capture remain. Six core
suites and renderer/UI checks pass; native/Java/package checks pass. Actual
handheld startup still needs confirmation. No optimization gain is claimed.

## Preview 17 scheduling correction

Preview 16 fixed indefinite display starvation but regressed heavy sections to about 1 FPS on the handheld. Late-update suppression bundled feedback work into large unsubmitted GPU command buffers. Presentation now depends only on the wall-time cap, with expired display slots discarded. No shader/quality/timing changes. See T3K-ANDROID-STARTUP-REGRESSION.md for the deferred-GPU reproduction and validation. Actual performance recovery remains unconfirmed on the device.

## Preview 18 gameplay drawing correction

Restore omission of overdue optional pinned-history fine drawings, preserving every logic/input update and authored history boundary. This is separate from integrated-feedback submission; the latter keeps Preview 17 behavior. Seven suites, desktop timed gameplay and Level 9 soak pass. On-device recovery pending. Internal updates remain 120 Hz in the existing 60 Hz presentation mode.

## Preview 19 internal 60/120 Hz sampling

Enhanced mode now matches internal updates as well as presentation to the selected Android refresh target. All scene cadences and temporal effects use rational elapsed authored time. Original mode is unchanged; existing Windows defaults remain. See T3K-ANDROID-60HZ-UPDATES.md for implementation, complete timed validation and package checks. Actual handheld performance remains unmeasured.

## Preview 22 upstream fixes

Android Back > Game provides five native save slots, save/load and remembered furthest-level options. Saves now support Original, 60 and 120 Hz modes, with extended partial-GPU-history continuation. The stale bonus-round terminal event is reset for each new round. See T3K-UPSTREAM-2026-12-01.md for upstream sources, format compatibility and exact RAM/image validation. Handheld confirmation pending.

## Preview 23 slide joystick

Controls > Touch movement selects Slide or Slide joystick independently of Buttons/Gestures actions. The new mode retains relative movement inside 10% horizontal screen travel, smoothly adds held rotor movement outside that region, and reaches the native analog-stick maximum at 25%. See T3K-TOUCH-JOYSTICK.md for validation and save compatibility.
