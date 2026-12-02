# Android spike descent: first optimization pass

2026-11-26. User reports AYANEO Pocket Air Mini runs normal gameplay at full
speed but slows down on the avoid-the-spikes descent on every stage. No device
was connected for profiling; measurements below are desktop Vulkan/D3D12 on the
RTX 4070 Ti, with native game logic, CRT disabled and no interpolation.

## Findings

The descent caller is 0x8001E66E in TempestSessionLevelClear. Two paired full-game
runs per path each exercised 1,076 descent samples. Every sample used the
elapsed-time feedback path. Ordinary gameplay can skip non-displayed fine
rendering samples; feedback scenes must still advance their history at 120 Hz,
including on a 60 Hz display. Previously those hidden updates also performed
YCrCb-to-RGB conversion into a scene texture which was never presented.

The existing feedback path first paints current geometry into a transparent
layer, warps history into a separate full-size RGBA16F target, then integrates
warped history and paint into the next history target. This is a shared cost
across levels. Stage costs and resolution comparisons on the desktop do not
establish the bottleneck on the user's device.

## Implemented

- Fuse history transport and coupled temporal integration into one pass.
  Current paint remains separately composed in display-list order, preserving
  overlap/coverage semantics. No source deposits or geometry samples are dropped.
- Zoom uses the original transported quad coordinates directly. The shader
  retains the intermediate half-float rounding and original neutral arithmetic.
  An initial affine-coordinate prototype failed brightening comparisons and
  was replaced, rather than accepting amplified differences.
- Ripple performs its same lookup/displacement in the integration shader.
  Unsupported orders, nearest/raw zoom selectors and 8-bit targets retain their
  established paths. Original-rate rendering is unchanged.
- Suppress only final output conversion on samples that will not be displayed.
  Simulation and feedback still advance on every required sample. Captures and
  temporal/motion traces explicitly retain output, and later redraws work.

A fused update removes one full-screen floating target write and read. At 1080p
that is 33.18 MB of logical traffic per update, or 3.98 GB/s at 120 updates/s,
before accounting for caching, compression and tile memory. This is a traffic
estimate, not a measured DRAM bandwidth saving. No blur/brightness/cadence,
resolution, gameplay, touch or menu settings were reduced.

## Evidence

- 2,160 moving/overlapping feedback comparisons per backend, zoom and ripple,
  standard and expanded views, steps 1/5, 2/5 and 1/6. Largest displayed byte
  difference: Vulkan 1/255; D3D12 zero. Both brightening and darkening covered.
- 270 output-suppression samples per backend: feedback bytes exactly equal to
  always-output rendering, suppressed output target untouched, shown pixels
  equal, and subsequent redraws equal. Pinned, fused and separate paths covered.
- Four actual descent captures (4270/4350/4430/4510) differ by at most one byte;
  largest mean channel difference 0.000656/255. The snapshots complement the
  per-frame moving-history tests, rather than proving motion from stills alone.
- Existing full timing/render suites pass on Vulkan and D3D12, including the
  1,568-state irregular-presentation history checks and neutral pigment tests.
- All five core CTest suites pass. Final 60 Hz native combat route completes
  2,400 gameplay updates / 9,525 total pictures; warp-game validation completes
  13,459 pictures. ARM64 native build and shader validation pass.

The isolated completed-GPU batch benchmark uses 510 warmup updates, then 1,800
updates per trial, three trials per path at 1920x1080. Latest medians:

- vulkan: 0.068786 -> 0.043557 ms (36.7% lower).
- direct3d12: 0.146598 -> 0.128968 ms (12.0% lower).

This measures the synthetic feedback/render batch, not whole-game frame rate or
GPU timestamps. Paired whole-game desktop descent means/medians showed only
small differences within run-to-run variation; no substantial whole-game desktop
speedup is claimed. Phone benefit remains to be measured. Preview 8 is the
on-device performance test candidate, retaining Preview 7 UI and controls.

Raw logs and repeatable scripts are in adjacent tempest-profile: profile_spike_section.py,
profile_spike_fusion.py, compare_spike_visuals.py, profiles/spike-section, and
spike-feedback-{fusion,bench}-*.log. T3K_FUSED_FEEDBACK_CHECK=1 runs the opt-in
comparison/benchmark; T3K_FUSED_FEEDBACK_BENCH_ONLY=1 skips readback tests for
quiescent batch measurements. T3K_SEPARATE_FEEDBACK=1 retains the separate
transport path for diagnostic A/B runs. These are not new user menu options.
