# Android on-device performance capture

Preview 9, 2026-11-26. Preview 8's fused feedback helps on the user's AYANEO
Pocket Air Mini, but spike descent, death and approach still slow down, while
normal gameplay maintains full speed. These scenes share high-frequency feedback.
Desktop scene recordings show approach often has fewer primitives than ordinary
play, so primitive count alone does not explain the report. This does not identify
the remaining CPU/GPU bottleneck on the handheld.

## Use

1. Back -> Graphics -> Start performance capture.
2. Return to play for about 30 seconds, including normal play and the slow scenes.
3. Back -> Graphics -> Save performance report. Save Tempest-performance.csv
   somewhere accessible (for example Downloads), then share the file for analysis.

Saving stops capture. The last 8,192 updates are retained in a bounded memory
ring (about 68 seconds at 120 updates/s, longer when slower). Starting a new
capture clears the old one. Cancellation or save failure keeps the captured
report for retry. Recording is off by default, is not saved as a setting, and
stops on game restart. Export snapshots survive asynchronous picker callbacks.
The suggested CSV filename is supplied by our Activity because SDL's Android
save-dialog implementation does not forward its location argument as a title.

## Measurements and limits

Reports include output dimensions, graphics/timing settings, scene/caller labels,
frame intervals, whether a picture was presented, geometry counts, feedback counts
and exclusive CPU/driver wall-time scopes. Preparation, audio, decoding, drawing,
submission and presentation remain distinct. Pacing sleep is a separate scope;
menu/background pauses are excluded from intervals and enclosing scopes.

There are no disc assets, imported paths, high scores or save-state contents.
While playing the recorder only copies timing/counter snapshots into memory:
no CSV formatting, file writes, per-word memory counting, texture hashing or
forced GPU waits. Formatting/export happens while paused. CPU/driver wall times
include backpressure and are not isolated GPU execution timestamps. Optional
recording still has measurement overhead; first complete interval is retained
only after a starting boundary. GPU timestamps/captures are not claimed.

## Validation

- Six CTest suites pass, including bounded-ring wrap, chronological output,
  pause exclusion, stopped-data retention, exact export bytes, cancellation and
  failed-write retention.
- Widget UI test covers start/stop/save routing, submenu Back, and ensures left/
  right on Save does not launch a picker. Rendered Graphics preview inspected.
- Portable native host uses the same recorder through T3K_LIVE_PROFILE_CSV for
  validation. A 60 Hz route completes 2,400 gameplay updates / 9,525 pictures;
  its final 8,192 records include 538 travel and 2,400 entry samples. A second
  route completes 3,600 gameplay updates / 9,523 pictures; its final 8,192
  records include 640 death and 2,400 entry samples. CSV columns, chronological
  frame ordering and nonnegative timings validated. Hidden feedback updates
  are recorded even when final conversion/presentation is skipped.
- Android ARM64/Java build, signature, 16 KiB ZIP alignment and packaged-library
  equality checks pass. No Android device was connected; actual picker/export
  and performance collection on the handheld remain pending.

The renderer, simulation, input, quality and timing behaviour retain Preview 8.
This revision adds diagnostics, not a further claimed frame-rate improvement.
Raw evidence: adjacent tempest-profile/android-9-*.log and
profiles/mobile-capture-validation/{validation,scene-summary}.json. The helper
validate_mobile_capture.py repeats both portable host routes. Normal Windows
release behaviour is unchanged unless its diagnostic environment flag is set.
