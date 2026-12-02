# Handheld capture and presentation scheduling

Source: user-provided Tempest-performance.csv, Preview 11, Vulkan, 1280x960,
60 Hz display mode with 120 Hz internal updates. The retained 8,192 samples
cover gameplay, transitions, spike descent, clear, bonus and approach. There
are no death-kind samples in this capture.

## Findings

| Section | Samples | Mean update interval | Approx. update rate | Mean presentation-call time |
| --- | ---: | ---: | ---: | ---: |
| gameplay | 4080 | 8.336 ms | 120.0/s | 4.108 ms |
| spike descent | 807 | 19.603 ms | 51.0/s | 14.887 ms |
| approach | 1600 | 12.834 ms | 77.9/s | 7.347 ms |

Spike descent spends 14.887 ms of its 19.603 ms mean interval in the measured
presentation scope, versus 4.600 ms in the remaining measured scopes. About
99.75% of descent updates are presented despite the intended 60 Hz output /
120 Hz update separation. Normal gameplay maintains roughly 120 updates/s;
approach averages roughly 78 updates/s. Presentation includes command flushing,
driver backpressure and swap/display waiting: these are not GPU timestamps.
This supports targeting the presentation path, not claiming a particular shader
is responsible or that the gameplay CPU alone is too slow.

## Confirmed scheduling defect

The previous cap used nextFinePresent += displayPeriod. If a blocking present
pushed completion past that deadline, the deadline could stay behind actual
time, making consecutive simulation updates eligible to present. Integrated
feedback still needed every update, but the scheduler also converted and
presented output on those overdue updates. The old late-frame policy only
reduced non-boundary pinned drawing; it did not suppress optional presentation
for the integrated feedback path.

Preview 12 separates optional display admission from mandatory simulation and
feedback work. A bounded integer credit enforces the configured display/update
ratio, completed presentations discard missed deadline debt, and overdue fine
updates prioritize simulation rather than another display. All feedback updates
continue. Once caught up, display resumes at the allowed cadence. Scene changes,
pause and restore reset/shift presentation scheduling without changing simulation
clocks, artwork, effect math or input sampling. Requested screenshots override
display suppression, and temporal captures still receive output. Original-rate
(divisions=1) behaviour remains unchanged. Uncapped validation retains every
eligible fine display because it has neither a cap nor live lateness.

## Validation

- Seven CTest suites pass. New scheduling tests cover 30/40/60/120 Hz output,
  a long blocked present, missed-deadline recovery without a display burst,
  pause/resume and a slow-presentation model.
- The controlled model uses the capture's approximate 4.6 ms non-present work
  and a 15 ms blocking display. It completes all 1,200 simulation updates in
  10.005 seconds with 299 displays / 901 hidden updates. This is a deterministic
  scheduling model, not an Android performance measurement.
- Two complete scripted native routes retain exactly matching per-frame scene,
  caller, phase, step, geometry and feedback counts across 8,192 records each
  versus the pre-change recorder fixtures (16,384 comparisons, zero differences
  in the 15 compared fields). Display decisions intentionally differ.
- Real-clock desktop check: 1,200 fine steps in 9.990 active seconds, 120.12 Hz,
  600 fine displays. Final totals 6,492 pictures and 27,021 audio blocks.
- ARM64/Java build, signature, 16 KiB alignment, CRC and packaged native-library
  equality checks pass. An explicit uint64_t max resolves the Windows/Android
  uint64_t underlying-type difference without changing scheduling semantics.

Actual improvement on the handheld remains to be measured. If expensive GPU
feedback work remains the limiting factor, its cost may move into submission
or become more visible once excessive swaps are removed. Preview 12 retains
optional performance capture for a second on-device comparison, ideally also
including death. It retains the Preview 11 fullscreen correction and the
original imported title wordmark.

Evidence is in adjacent tempest-profile/profiles/pocket-air-mini (input copy,
analysis.json, scheduler-game-parity.json), mobile-capture-validation-12,
android-12-*.log and tests/t3k_presentation.cpp. The original user attachment
is preserved. No game data or imported assets are included in the package.
