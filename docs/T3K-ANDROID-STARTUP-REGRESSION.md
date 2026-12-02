# Android startup regression investigation

Preview 16: targeted presentation-starvation investigation

Uses all 11 Preview 11 native SPIR-V shader modules byte-for-byte. No experimental shader math, LUTs or vector discard changes.
Reintroduces the presentation scheduler with a bounded late-update suppression policy. It admits the initial picture even when late, and admits visible progress after 100 ms of sustained lateness (or the configured display period if slower). Every simulation/feedback update still executes; no timing or effect constants are changed. The downstream pinned-picture gate respects that admission.

Reproduction with the original scheduler: 1200 updates with 9 ms or 12 ms non-present work produced ZERO displays. Corrected scheduler: 100 and 134 displays respectively. The recoverable 4.6 ms work / 15 ms swap case remains unchanged: 299 displays in 10.005 seconds.

Desktop Vulkan timed validation: 1200 gameplay updates / 600 displays in 9.990 active seconds, 120.11 simulation Hz. This does not verify startup on the affected Android GPU.

Install over the existing app; imports and settings are preserved. This is a diagnostic build, not a claim that the device-specific failure is conclusively diagnosed. If it starts, then presentation starvation was a viable cause with known-working shaders; the optimized shaders still need their own separate device test.

The failed Preview 13 shader also exceeded SDL Vulkan's 4096-byte uniform range (4192 bytes). Preview 14 reduced that block to 2144 bytes but retained the unbounded late-presentation suppression. Therefore its continued failure did not isolate shader compatibility. Both defects must be distinguished rather than assuming the second result exonerates the scheduler.

## Preview 17: deferred GPU submission regression

Preview 17: remove deferred-feedback batching regression

Preview 16 starts successfully on the user's device, but heavy effect sections fall to approximately one displayed frame per second. Its 100 ms late-update safety policy is retired.

Cause identified in the normal SDL GPU renderer draw path: target/uniform/renderer flushes encode commands, but GPU_RenderPresent is the submission boundary. Hidden integrated-feedback updates therefore accumulate in the same GPU command buffer. A CPU-wall-time gate cannot infer how much deferred GPU work it has accumulated.

Presentation now uses only the selected wall-time cap. Simulation lateness does not suppress display. Update-credit gating is also removed: it could hide a ready picture immediately after a blocked swap. Expired display deadlines are discarded after a completed present so a long swap does not accumulate stale display slots. No simulation updates are deleted and no effect time constants, shaders, precision, resolution or input behavior change.

A deferred-GPU reproduction with 4.6 ms CPU work per sample shows Preview 16's sustained-late branch accumulating batches of 22 updates. At an assumed 40 ms GPU cost/sample, modeled display rate is 1.04 Hz. The corrected scheduler submits one sample per display in that overload case. These are model outputs, not device benchmarks or promised performance.

Validation: seven core suites; deferred GPU scheduling regression; desktop Vulkan real-time 1200 gameplay updates / 600 displays in 9.991 active seconds (120.11 simulation Hz); Level 9 3600-update combat soak. All 11 native SPIR-V modules in the APK match Preview 11 byte-for-byte. ARM64/Java build, package CRC, signature, native-library equality and 16 KiB alignment pass.

Install over the existing app; imported game data and settings are retained. Performance recovery on the affected handheld still needs confirmation. Device reports now correctly identify Preview 17.

Source evidence: research/tempest-profile/deps/SDL/src/render/gpu/SDL_render_gpu.c, GPU_RunCommandQueue encodes uploads/draw commands; GPU_RenderPresent submits the command buffer and acquires a new one. Readback has a separate explicit submission path, which is not part of ordinary gameplay. SDL_FlushRenderer alone is not an alternative GPU submission boundary.

## Preview 18: pinned gameplay regression

Preview 18: restore ordinary-gameplay catch-up drawing policy

The Preview 17 handheld capture confirms a gameplay simulation regression from approximately 120 to 49 updates/s. Displayed FPS remained around 46-49. Preview 17 drew all gameplay samples; Preview 11 could omit optional intermediate pinned-history drawings while continuing logic and input.

Preview 18 restores that omission only when feedback sampling is pinned, the sample is not an authored boundary, and no screenshot forces drawing. Integrated feedback is excluded and retains Preview 17 submission behavior, avoiding the Preview 16 1 FPS batching regression. No shader, precision, resolution, authored speed or input changes.

This controlled fix still uses the existing 120 Hz internal update architecture with up to 60 Hz display on a 60 Hz handheld. Refresh detection is selecting the 60 Hz presentation mode; this does not select 60 Hz internal updates. A true 60 Hz internal mode is a separate timing change requiring rational-step/effect validation.

Seven core suites pass, including an overload model processing 1200 logic updates and all 240 authored history boundaries in 10.014 modeled seconds while drawing fewer optional samples. Desktop Vulkan timed validation completes 1200 gameplay updates / 600 displays in 9.991 active seconds. Level 9 combat soak passes 3600 updates. All 11 packaged native SPIR-V modules match Preview 11 byte-for-byte. ARM64/Java build, signature, package CRC, native-library equality and 16 KiB alignment pass.

Install over the current app. Imported data and settings are retained. Recovery on the affected handheld still needs confirmation.

Detailed capture comparison is preserved in research/tempest-profile/profiles/pocket-air-mini/comparison-preview17.md and comparison-preview17.json. Independent captures differ in workloads; the smaller heavy-scene differences are not yet established as reproducible regressions.
