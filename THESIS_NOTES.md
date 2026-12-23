# Thesis notes: sources, third-party material and tools

This file collects everything that has to be mentioned in the thesis: which literature the
implementation follows, which data and code come from somewhere else, which tools were used to make
reference data, and where AI assistance was used. Add an entry here whenever one of these changes,
so the thesis text can be written from this list.

## 1. Base framework

- Lightwave, the teaching renderer of the Computer Graphics group (Saarland University), is the
  base of this renderer (`include/lightwave`, scene format, test harness, BSDF/shape/camera interfaces).

## 2. Literature the implementation follows

| Topic | Source | Where in the repo |
|---|---|---|
| Stochastic progressive photon mapping (SPPM) | M. Pharr, W. Jakob, G. Humphreys, *Physically Based Rendering: From Theory to Implementation*, 3rd ed., 2016, section 16.2. The method itself: T. Hachisuka, H. W. Jensen, "Stochastic Progressive Photon Mapping", ACM Trans. Graph. (SIGGRAPH Asia) 2009. | `src/integrators/sppm.cpp` |
| RGB to spectrum upsampling | W. Jakob, J. Hanika, "A Low-Dimensional Function Space for Efficient Spectral Upsampling", Computer Graphics Forum (Eurographics) 38(2), 2019. | `src/spectral/uplifting.cpp` |
| Emission (illuminant) spectra from RGB, grey special case | Pharr, Jakob, Humphreys, *Physically Based Rendering*, 4th ed., 2023, chapters 4 and 5 (the same design: scale by twice the largest component, multiply by the illuminant). | `src/spectral/uplifting.cpp` |
| Hero wavelength spectral sampling (planned) | A. Wilkie, S. Nawaz, M. Droske, A. Weidlich, J. Hanika, "Hero Wavelength Spectral Sampling", Computer Graphics Forum (EGSR) 33(4), 2014; and the 4th edition of the pbrt book, chapters 4 and 5. | not implemented yet |

The deviations from the book (for example the extra surface test and surface-area correction in the SPPM
photon gather, which are not in pbrt) are described in `HANDOFF.md` and in section 2a below.

## 2a. Boundary ("seam") correction in the SPPM photon gather

pbrt gathers every photon inside a **sphere** of radius R around the visible point and divides by the
disc area pi*R^2. Near corners and edges this has two biases that only vanish as R shrinks:

- **Corners (coloured band):** the sphere also contains photons that landed on the neighbouring wall,
  which carry that wall's light.
- **Edges (dark line):** part of the disc hangs over the end of the surface, where no photons can land,
  but the estimate still divides by the full disc area.

Two corrections reduce them (code marked `SEAM EXTRA LOGIC` in `src/integrators/sppm.cpp`):

1. **Disc-shaped search region (a flattened kernel).** A photon only counts if
   - its surface normal is similar to the visible point's: |n_photon . n_vp| >= 0.9 (about 26 degrees), and
   - it lies close to the visible point's tangent plane: |n_vp . (x_photon - x_vp)| <= 0.35 R.

   So the sphere is squashed into a disc (slab of thickness 0.7 R) and photons on surfaces with a
   different orientation are rejected. This is the standard remedy described by Jensen: use a disc
   instead of a sphere and check the surface normal of the photons (H. W. Jensen, *Realistic Image
   Synthesis Using Photon Mapping*, A K Peters, 2001, chapter on the radiance estimate; check the
   exact section before citing).

2. **Surface-area fraction (boundary correction).** In the camera pass, the fraction f of the disc that
   actually lies on the visible point's surface is estimated with probe rays, and the photon flux is
   divided by f (that is, the density is computed over f * pi*R^2 instead of pi*R^2):
   - probe rays start 0.5 R above the tangent plane and shoot down along the normal;
   - a probe counts as "on the surface" if it hits at the expected distance (within 0.35 R) with a
     similar normal (|dot| > 0.9), or if it is blocked from above (an object resting on the surface
     says nothing about where the surface ends);
   - first 4 probes near the rim (0.95 R); if all 4 count, f = 1. Otherwise 24 probes spread evenly
     over the disc area (Fermat spiral) give f;
   - f is clamped to at least 0.2, and recomputed every iteration because R shrinks.

   This is our own construction. It follows the general idea of boundary correction in density
   estimation (correct the kernel area where it is cut by a boundary; the "renormalisation" or
   "cut-and-normalise" correction, see M. C. Jones, "Simple boundary correction for kernel density
   estimation", Statistics and Computing 3, 1993; verify before citing), which has also been studied for
   photon maps; no paper is known to us that uses exactly these probe rays, so describe it as our
   own extension. Related work to check and possibly cite: H. Hey, W. Purgathofer, "Advanced Radiance
   Estimation for Photon Map Global Illumination", Computer Graphics Forum (Eurographics) 2002, which
   addresses the boundary bias of the radius-based estimate (verify the content before citing).

Limits: the thresholds (0.9, 0.35 R, 0.5 R, 24 probes, 0.2) were chosen by hand, not tuned; on surfaces
that curve noticeably within R the normal and plane tests can reject valid photons (slight darkening);
the probes add a little noise and cost extra rays. Both corrections only change the estimate near
boundaries and become irrelevant as R goes to zero, so SPPM stays consistent. Tests:
`tests/sppm/seams/seam_corner.xml` and `seam_tiles.xml` (the plain pbrt gather fails their limits).

Measured against the path-traced references of the seam tests:

| Test | Plain pbrt gather | With both corrections |
|---|---|---|
| `seam_corner` (mean absolute error) | 0.00474 | 0.00354 |
| `seam_tiles` (mean signed error) | 0.00026 | 0.00007 |

**Decision (2026-11-27): keep both corrections as they are.**

- Part 1 (disc-shaped region: normal threshold + plane-distance check) **is** the established remedy
  from the literature (Jensen). It is already implemented; nothing is left to add later.
- Part 2 (area fraction) is the only piece without a direct reference: the principle is the boundary
  renormalisation from density estimation (Jones 1993), the probe-ray measurement is our own.
- Do **not** remove part 2 alone: with only part 1, the seam line got about 44% darker (part 1 throws
  away the neighbouring photons that were partly hiding the missing disc area). Either keep both or
  remove both (pure pbrt, then loosen the two seam test limits).
- Possible later improvement: replace the probe-ray measurement by a published method, if one fits
  better (e.g. look at Hey and Purgathofer 2002).
- Thesis wording: "pbrt's gather, plus Jensen's disc-shaped search region with a normal test, plus a
  boundary renormalisation (Jones 1993) whose area fraction is measured with probe rays", backed by
  the error table above.

## 3. Third-party data and code

| File | Origin | Notes |
|---|---|---|
| `data/spectral/srgb.coeff` | Supplementary material of Jakob and Hanika (2019), `tables/srgb.coeff`, copied unchanged. | Coefficient table for sRGB, 64^3 entries. The supplement has no licence file, so it is credited by citation. `src/spectral/uplifting.cpp` contains an own loader and lookup (the supplement's `rgb2spec.c` was read as the specification of the file format and the lookup, but not used, because it relies on x86 SIMD headers). |
| `src/spectral/tools/cie_tables.hpp` | CIE 1931 2-degree colour matching functions and CIE D65 at 1 nm, taken from Mitsuba 3 (BSD licence), which uses the official CIE tables. | Generated by `src/spectral/tools/oracle.py tables`. |
| `unittests/spectral/golden_data.hpp` | Reference values computed with Mitsuba 3.9 (`scalar_spectral` variant). | Generated by `oracle.py golden`. Used only by the unit tests. |

## 4. Tools used to create reference data

- Mitsuba 3 (W. Jakob et al.) was used to render the reference images of the SPPM tests
  (`tests/**/*_ref.exr`, scenes in `tests/sppm/tools/*_reference.xml`) and as the oracle for the
  spectral unit tests (CIE tables, sRGB conversion, spectra).
- The unit tests compare against the reference values; they do not compare against Mitsuba's
  spectra directly, because different spectra can give the same colour (metamerism). The round
  trip colour -> spectrum -> colour is what is tested.

## 5. Use of AI assistance (Claude, Anthropic)

Claude (Claude Code) was used as follows. Everything was reviewed, built and run by the author.

- **Tests and test scenes:** the SPPM regression tests and their scenes (`tests/sppm/**`, including the
  seam tests and the scripts in `tests/sppm/tools`), and the spectral unit tests
  (`unittests/spectral/upsampling.cpp`, the data generator `oracle.py`). The tests were checked by
  confirming that a correct implementation passes them and that deliberately broken implementations
  fail them.
- **Scene generation:** test and demonstration scene files.
- **SPPM:** the integrator was implemented following the pbrt book (section 16.2). Claude helped
  analyse the colour and dark-line artefacts at surface edges and wrote the fix in the photon gather
  (geometric same-surface test and surface-area fraction in `src/integrators/sppm.cpp`, marked
  "SEAM EXTRA LOGIC"; active, with the plain pbrt line left commented next to it). It reduces the usual
  photon-mapping boundary bias, which otherwise only shrinks with the radius. Claude also
  wrote the specular continuation of the camera pass (visible points are placed behind mirrors and
  smooth glass, as in pbrt section 16.2.2), with `Bsdf::isDelta()` in `include/lightwave/bsdf.hpp`, and
  the glass bunny caustic scene `scenes/glass_bunny_sppm.xml`.
- **Spectral upsampling:** the table loader and lookup in `src/spectral/uplifting.cpp` were written by
  Claude from the paper's supplementary material. The author implemented the CIE tables and the
  colour conversion (`src/spectral/spectrum.cpp`).
- **Hero wavelength sampling:** implemented by the author following Wilkie et al. (2014) and pbrt-v4,
  with Claude used as a tutor (explanations, pointers to the paper and to pbrt, code review). Claude
  wrote these pieces of `include/lightwave/hwss.hpp` on request: `HwssWavelengths::sampleUniform`,
  `operator[]`, `pdf()`, `terminateSecondary()`, `secondaryTerminated()`, its `operator<<`, and
  `safeDiv` for `HwssValues`; and the unit test `unittests/spectral/hwss.cpp`. The two classes, the
  wavelength spreading with wrap-around and the pdf initialisation were written by the author.
  - The first spectral path tracer stage (uplifting at a wavelength set, spectrum to linear sRGB,
    `SpectralBsdfSample` and `sampleSpectral`, the spectral `Intersection` functions,
    `Diffuse::sampleSpectral`, `LiSpectral`, and the test `unittests/spectral/conversion.cpp`) was
    first written by Claude as a worked example. The author removed it and typed it in again
    following that example (commit `42c0119`).
  - Claude also wrote a complete reference implementation of the remaining stages (light sampling,
    the other BSDFs, dispersion, MIS over the wavelengths, spectral SPPM) in a separate copy outside
    this repository, used to guide and check the author's own implementation. `HWSS_ROADMAP.md` was
    derived from it. Record here how each stage ends up being written.
- **Documentation:** `HANDOFF.md` and other explanatory notes were written with Claude.

Suggested wording for the thesis (adapt to the declaration form of the university):

> The SPPM integrator follows section 16.2 of Physically Based Rendering (3rd ed.). The spectral
> upsampling uses the coefficient table from the supplementary material of Jakob and Hanika (2019).
> Claude (Anthropic) was used to write the tests, the test scenes and the table lookup, and to help
> find and fix artefacts in the photon gather. All code was reviewed and tested by me.

## 6. Open items

- Check the declaration rules of the university / supervisor for AI tools and place the statement
  accordingly.
- Verify the DOI and the download location of the supplement before citing them.
- Update section 5 and section 2 when hero wavelength sampling and the spectral SPPM are added.
