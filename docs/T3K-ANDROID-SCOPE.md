# Android port scope — agreed direction, 2026-11-26

Stable Windows revision 3 and jedeyesniv-art's handoff remain the baseline. Android is a
thin platform host over the same native game and renderer, with platform-specific
UX. No Android executable has been built or validated at this checkpoint.

## Product contract

- ARM64 Android, modern Snapdragon-class devices as the initial target.
- OpenMinotaur vector widget UI, opened by Android Back/controller Back; pause
  gameplay while the overlay owns input. Back closes the overlay before leaving.
- Automatic drawable resolution and proportional aspect; respect display cutouts
  for HUD and controls. No window/fullscreen, CRT or timing menu.
- Enhanced mode chooses 120 when an actual usable high-refresh/adaptive mode
  supports it; 60 otherwise. Query/request Android display modes and observe the
  resulting mode. VRR presence alone must not be treated as proof of 120 support.
- Original selects standard vector rendering and one update/draw per authored
  reference tick, restoring original-strength effect steps. This is the existing
  selected pacing profile, not an exact hardware slowdown reconstruction.
- Controller support retained. Touch horizontal relative motion in the left two
  thirds feeds the existing rotor path; right-side fire/jump/zapper overlays.
  Track fingers separately so sliding and multiple action buttons work together.
- Most recent meaningful enabled input selects touch/controller. Ignore stick
  noise and generated touch-to-mouse events. Release prior-source held actions
  and clear rotor residuals on handover; no stuck fire/jump or synthetic motion.
  Either source can be disabled in options; ensure a usable way to re-enable it.
- Capture a touch's role at finger-down, without changing it on region crossing.
  Finger-up, focus loss, overlay open and backgrounding release all held input.
- Reuse existing controller mapping, stick curve and gain behaviour. Touch has
  relative gain; it does not inherit the analog stick response curve.

## Widget integration finding

OpenMinotaur modules/live_widgets/widget_runtime.h exposes a CPU-only document,
snapshot, event and draw-list layer. widget_renderer.h explicitly owns a GLES3
backend and GL framebuffer handles. Reuse the runtime/vector definitions, with
an SDL GPU draw adapter for T3K; do not assume its GL renderer can draw directly
into the Vulkan renderer. Inspect deeper dependency/licence requirements before
copying the bounded widget subset. Do not import the whole Minotaur host.

## Import and asset pack

Read-only inventory of Tempest3000-reconstructed.iso:

| File | Bytes |
|---|---:|
| /NUON/NUON.RUN | 5,294,842 |
| /NUON/NUON.N16 | 202,752 |
| /NUON/NUON.DAT | 736,636,928 |

The existing compressor identifies 19 PCM tracks at 32 kHz, signed 16-bit
big-endian stereo, using the track table in NUON.RUN. Their total duration is
about 95.92 minutes. NUZ already replaces this PCM with Vorbis; simply removing
the disc filesystem does not create another dramatic compression gain. At
192 kbit/s, music alone is approximately 138.1 MB decimal before container/data
overhead; this is arithmetic, not a measured encode or quality recommendation.

Import once through the Android picker; validate known program/track metadata,
extract required original data into a versioned application-private pack, then
run without reopening the source disc. Preserve source files and commit the pack
atomically only after checks pass. No game data belongs in the APK/source patch.
Keep program/data lossless initially: current native code still reads tables,
initial memory, sample banks and renderer provenance from the original image.
Do not mistake the lack of many bitmap assets for the absence of required data.

First implement pack-backed named-file access with original byte/sector semantics
so extraction can be checked independently from the audio change. Then support
direct compressed music playback at the audio boundary, preserving track IDs,
start offsets, sample counts, looping/seeking, stop/fade behaviour and gain.
Avoid a second lossy encode when importing an already compressed NUZ; retain its
encoded streams where their metadata and playback contract permit. Codec choice
and perceptual quality require auditioning; no size/quality target is locked yet.

## Engineering sequence

1. Isolate platform build; SPIR-V versions of every required game shader; Vulkan
   render parity tests on Windows before device comparisons.
2. Android lifecycle, storage/import and app-private settings; suspend clocks
   and audio correctly, preserve resumable game state across surface recreation.
3. Shared input arbitration + touch rotor/buttons; vector widget GPU adapter.
4. Automatic refresh/aspect and Original preset; extracted pack then direct audio.
5. Actual ARM64 device checks: visuals, inputs, resume, import, audio boundaries,
   and sustained death/transition/course workloads at 60/120.

References: https://wiki.libsdl.org/SDL3/README-android
https://wiki.libsdl.org/SDL3/CategoryGPU
https://developer.android.com/reference/android/view/Display
https://developer.android.com/training/data-storage/shared/documents-files

## Implementation checkpoint

See T3K-ANDROID.md for the implemented development preview, import contracts,
compact button and gesture styles, verification, and unvalidated device work.
