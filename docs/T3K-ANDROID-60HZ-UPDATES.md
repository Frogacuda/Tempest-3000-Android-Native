# Android refresh-matched internal updates

Preview 19: Android internal updates follow the detected 60/120 Hz target

Enhanced mode now sets both its internal sample frequency and presentation target from the existing Android display selection. A 60 Hz device runs gameplay, input sampling, geometry and accumulated feedback at 60 samples/s; a supported high-refresh device retains 120. Original mode retains the configured authored scene cadence and original-strength effect steps.

The immutable timing profile owns an independent updateHz field. Every scene builds rational numerator/division steps from that target. At 60 Hz: 24 tick/s gameplay/menus/death/entry use 2/5 tick per update; 20 tick/s travel uses 1/3; 48 tick/s clear uses 4/5; 36 tick/s bonus uses 3/5. Physics, authored discrete events, animation and palette clocks continue to use authored time. Temporal paint/decay and zoom/ripple displacement consume that same elapsed fraction. No interpolation, shader math, precision, resolution or quality reduction.

Host gameplay pacing and the pinned-drawing lateness allowance use the selected internal frequency. Desktop validation input patterns and the ten-second validation endpoint also account for the selected rate. Integrated effects retain Preview 17 submission behavior; pinned gameplay retains Preview 18 catch-up drawing. Existing Windows default behavior is preserved; native_update_hz is a non-UI diagnostic/host setting, automatically set on Android each run. It is not an additional user-facing option.

Validation:
- Seven core suites pass, with expanded 60/120 Hz checks for all configurable scene rates, palette/event counts, movement, bonus duration, death/life/sound rules and ring rewards.
- Expanded Vulkan renderer checks cover 3008 states, including the 60 Hz 4/5, 3/5 and 1/3 steps. Equal-time 60/120 accumulation differs by at most one output byte for fading, neutral and brightening tests. Spatial transport/display independence checks pass.
- Complete timed Vulkan sessions: 600 gameplay updates / 600 displays in 9.975 active seconds at 60 Hz; 1200 updates / 600 displays in 9.991 seconds with the 120 Hz update / 60 Hz presentation control.
- Level 9 combat soaks cover 1800 updates at 60 Hz and 3600 at 120 Hz (equal authored duration). Original mode on a 60 Hz host passes 240 gameplay updates.
- ARM64/Java build, signature, package CRC, native-library equality and 16 KiB alignment pass. All 11 packaged native SPIR-V modules remain byte-identical to Preview 11.

Performance improvement on the affected handheld remains to be measured. The planned sample workload on a 60 Hz device is halved; this is not a claim of doubled displayed FPS. Reports now include native_update_hz explicitly.

Install over the current app; imported game data and settings are retained.
