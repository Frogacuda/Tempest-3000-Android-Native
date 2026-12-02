# Upstream fixes integrated 2026-12-01

Preview 22: jedeyesniv-art's save-state, progression and bonus-round fixes

Ported the requested upstream fixes into the shared native runtime and Android UX:
- 082d295: archive the fractional simulation, host clock/counters, jump/contact/fire state and background timing, allowing saves with Enhanced scene timing enabled.
- 327114d: remember the furthest unlocked level in private userdata/t3k_progress.txt and restore it on subsequent runs. Desktop retains the upstream Start level setting; Android adds Remember furthest level under Game.
- d6caf33: clear the bonus course's terminal event at each new round so a previous missed/finished result cannot immediately end the next round.

Android Back > Game now contains Save slot (1-5), Save state, Load state, Remember furthest level and Back, with slot/save-error feedback. The default remembers progress. Existing data, controls, title numerals, launcher icon and refresh-matched 60/120 Hz updates are retained.

Native archive version 3 extends upstream v2 for this port: saves also contain partial pinned framebuffer history, rational feedback phase/carry, echo state, viewport, complete native numeric/ring/web/plane/stroke data, and the active timing profile. Loading preserves elapsed gameplay/audio time and rebases the presentation deadline without catch-up debt. Version 1 and 2 layouts remain readable; an actual version-1 state from Preview 19 was loaded successfully. Version-2 Enhanced states require 120 Hz internal updates. New states require matching experience/internal sample rate/authored timing; changing only the display cap is compatible. The guard refuses a mismatch instead of silently changing gameplay speed. Upstream v2 builds cannot read new v3 files. A phase that began with an open non-reconstructible local scene scope is refused, following upstream's restriction.

Validation:
- Seven core suites pass, including original-format archive checks and consecutive bonus rounds seeded with stale FE/FF events at all tested cadences.
- Native runtime pairs cover Original, 60 Hz play, 120 Hz play and a menu save: uninterrupted, same-process save/load and fresh-process load finish with identical RAM and identical comparison images. Slot 5 is included. Saves are forced after drawing their sample to exercise actual partial GPU history where applicable.
- GPU continuation tests resume 20 feedback-mode/cadence combinations with every subsequent feedback image byte-identical to uninterrupted rendering. Full 3008-state renderer suite passes on Vulkan and Direct3D 12.
- Real-clock 60 Hz load resumes exactly; measured 600 gameplay updates / 600 displays in 9.962 active seconds, desktop load 96 ms. This is not a handheld load-time claim.
- Progression checks: stored level 29 restores the selector's maximum to 29; disabling remembrance uses default 15 without deleting the stored progress; choosing desktop start level 41 writes 41.
- Android Game menu navigation, five-slot wrap, action handling, touch/controller routing and rendered layout pass. ARM64/Java build, signature, CRC, native-library equality and 16 KiB alignment pass. All 11 native SPIR-V shader modules and launcher icons are unchanged.

Install over Preview 21. Handheld confirmation of the new save UI/load path remains pending.

Upstream sources:
- https://github.com/jedeyesniv-art/Tempest-Collection/commit/082d295cde39bc9d8da030938143bb4cb839f497
- https://github.com/jedeyesniv-art/Tempest-Collection/commit/327114da34faee13c751409cdca30ff80b522aac
- https://github.com/jedeyesniv-art/Tempest-Collection/commit/d6caf33d42eb9e1f7e74ff920011713ffb5dfb57

The upstream commits were fetched and reviewed without merging/resetting the working tree or changing the staged original handoff. tools/test_t3k_state_pair.py is the portable, non-deleting replacement for the upstream machine-specific comparison script. Evidence is preserved under research/tempest-profile/upstream-2026-12-01.
