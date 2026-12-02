# Quality-preserving effect optimization pass

Preview 13 retains the existing full-resolution RGBA16F feedback/paint targets,
effect timing, geometry and presentation scheduling. Graphics -> Effect
optimizations switches this pass On/Off immediately for handheld comparison.
It defaults On in Enhanced mode; Original uses its reference path. Capture
separate reports for On and Off so the initial settings metadata stays clear.

## Temporal shader

The time-integrated shader previously evaluated three channel-wise affine powers
and quotients even when their gains were identical. Uniform darkening now uses
one scalar power/quotient, shared by RGB/YCrCb channels. Empty paint uses the
precomputed retention power directly; fully covered paint bypasses history work.

For native-threshold brightening, effective gain depends on rounded colour
magnitude (0..255). A small cached CPU table stores gain and gain^elapsed for
those magnitudes. The shader computes the shared coverage power once, then
combines it with the table's channel gains. The cache is invalidated on retention
or elapsed-step changes. No coverage is approximated or reduced to original-rate
samples. Signed coverage and the native brightening threshold remain supported.
An explicit branch keeps the reference vector-power expression out of the
optimized branch. Reference math remains available for diagnostics and the Off
option. These are algebraic rearrangements, with tiny rounding differences
bounded by the tests below rather than a claim of universal pixel identity.

## Paint path

Vector fragments with zero coverage discard before colour-gradient evaluation
and blending. Completely transparent vector/particle primitives are not emitted.
The vector batch now uses fixed stack storage instead of a per-batch heap
allocation. Source ordering, nonzero/signed opacity, coverage shape and radius
remain unchanged. This removes redundant work; it does not remove the full paint
pass or claim that all translucent overdraw has been eliminated.

## Validation

- Seven core CTest suites pass. The menu toggle and performance report routing
  are covered, and the rendered Graphics layout was inspected.
- 1,080 near-unity feedback samples per backend cover fading/brightening around
  the affine quotient's sensitive A=1 region. Vulkan and D3D12 comparisons pass.
- 32 varied paint pictures per backend cover zero-length/thick/clipped strokes,
  gradients, signed alpha and fully transparent geometry: exact displayed pixels.
- Existing full renderer suites pass on Vulkan and D3D12, including 1,568-state
  irregular-presentation feedback checks, neutral pigment, displacement, trail
  support and feedback half-life. Moving fusion comparisons also stayed within
  one colour step in the initial pass.
- Six actual-game captures against the preserved Preview 12 host cover descent
  and death: descent maximum difference 1/255 (largest mean 0.00000451/255);
  all three sampled death pictures match exactly. These stills complement the
  moving-feedback checks; they do not independently establish motion fidelity.
- Android ARM64/Java builds, signature, 16 KiB alignment, CRC and packaged native
  library equality checks pass. Actual handheld performance remains unmeasured.

Synthetic 1280x960 completed-GPU batches show small/inconsistent desktop timing
changes. No large desktop speedup or specific handheld improvement is claimed.
The math/paint switch permits direct device testing without a lower-quality
mode or another installation. Record normal play, approach, descent and death
with each setting separately if more profiling is needed.

## Reduced precision assessment (deferred)

The lower-level SDL GPU API includes packed B5G6R5/B5G5R5A1/B4G4R4A4 formats,
and Vulkan maps B5G6R5 to R5G6B5_UNORM_PACK16. The current SDL GPU *renderer*
only advertises RGBA8, ABGR2101010 and RGBA64_FLOAT colour targets; asking for a
logical RGB565 texture there can select a converted backing texture, rather than
saving memory bandwidth. A true 16-bit target needs explicit backend support
and device format-capability checks. Dithering inside the existing float target
would not reduce its storage bandwidth.

The paint layer additionally carries signed source coverage, so a normalized
16-bit RGBA paint buffer would lose more than colour precision. Quantized YCrCb
history also needs careful neutral handling: its neutral chroma is not exactly
representable in RGB565, and accumulated/dithered error can grow under brightening.
No reduced-precision mode or SDL dependency patch is included in Preview 13.

Raw evidence: adjacent tempest-profile/effect-opt-{vulkan,direct3d12}.log,
effect-full-{vulkan,direct3d12}.log, profiles/effect-optimization-13 and
android-13-*.log. T3K_EFFECT_OPT_CHECK=1 runs the added comparisons and synthetic
batches. T3K_REFERENCE_TEMPORAL_MATH / T3K_REFERENCE_PAINT retain diagnostic
reference behaviour for portable-host runs. CRT and interpolation were off.
