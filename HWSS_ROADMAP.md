# Hero wavelength spectral sampling: roadmap

Build it in this order. Every step has a test, so a bug is found in the step that caused it.
Tick the boxes as you go.

Main sources:
- A. Wilkie et al., "Hero Wavelength Spectral Sampling", EGSR 2014 (sections 3 and 4).
- pbrt-v4 book, chapter 4.6 (sampled spectra, wavelengths) and chapter 5.4 (film, sensor).
- pbrt-v4 source: `src/pbrt/util/spectrum.h`, `src/pbrt/film.h`, `src/pbrt/materials.h`,
  `src/pbrt/cpu/integrators.cpp` (`PathIntegrator::Li`).

Already done: CIE tables and XYZ to sRGB (`src/spectral/spectrum.cpp`), RGB to spectrum
uplifting (`src/spectral/uplifting.cpp`).

---

## Step 1: the two types

- [x] **Wavelength set** (one per camera path): 4 wavelengths in nm and their 4 pdfs.
  - Sample the hero from one random number in [360, 830), add the other 3 at equal spacing, wrap
    around the range.
  - Where should the random number come from so the sampler stratifies the heroes?
  - A way to terminate the secondary wavelengths (look at what pbrt's `TerminateSecondary` does to
    the pdfs and why).
- [x] **Spectrum values**: 4 floats with arithmetic (`+ - * /` with each other and with scalars),
  and a safe division for zero pdfs.
- [x] Where do they live? (`src/spectral/` next to the existing files is a natural place.)

Look at: pbrt-v4 `SampledWavelengths::SampleUniform`, `TerminateSecondary`, `SecondaryTerminated`,
and `class SampledSpectrum` in `util/spectrum.h`.

Test (unit test in `unittests/spectral/`):
- [x] all 4 wavelengths always inside [360, 830], also for u close to 0 and close to 1
- [x] spacing between them is (830 - 360) / 4 up to the wrap
- [x] after terminating, only the hero is left and the pdf compensation is what you expect

## Step 2: spectral path tracer, no dispersion

The RGB code keeps working the whole time: add spectral versions next to the RGB ones, move one
piece at a time, and compare against the RGB image.

- [ ] **2a. Interface decision.** Change the interfaces in place (everything breaks until all
  BSDFs, lights, `direct.cpp` and `sppm.cpp` are moved), or add spectral functions next to the
  RGB ones (incremental). Write down the new `Bsdf` functions and what the sample/eval structs hold.
- [ ] **2b. Helpers** (in `src/spectral/`):
  - uplift a `Color` to `HwssValues` at a wavelength set: once as albedo, once as illuminant
  - spectrum -> linear sRGB: `HwssValues` + `HwssWavelengths` -> XYZ (question-4 formula, needs
    Y_n from the contract in `uplifting.hpp`) -> `xyzToLinearSRGB`
  - unit test: averaged over many wavelength sets, a white illuminant converts back to (1, 1, 1),
    and a coloured one to its colour
- [ ] **2c. Diffuse BSDF** spectral `sample` and `evaluate`.
- [ ] **2d. Emission and lights**: `src/emissions/lambertian.cpp`, then `src/lights/`
  (point, area, directional, envmap). Emitted power is uplifted with `IlluminantSpectrum`.
- [ ] **2e. Spectral path tracer**: a copy of `pathtracer.cpp` as its own integrator, or a switch
  in the existing one. Wavelength set from `rng.next()` at the start of `Li`, convert to RGB at
  the end. `cameraSample.weight` in `src/core/integrator.cpp` stays as it is (it multiplies the
  converted RGB).
- [ ] **2f. Other BSDFs**: conductor, dielectric (constant n), rough conductor, rough
  dielectric, principled.
- [ ] No clamping anywhere; negative RGB values are allowed in the EXR.

Tests:
- [ ] white diffuse plane under a white light: matches the RGB render
- [ ] coloured multi-bounce scene (Cornell box): close, but **not** identical to RGB.
  Expected (spectral product vs RGB product); write down why for the thesis.
- [ ] `tests/` that use the path tracer: which ones still pass, which ones move a little, and why

## Step 3: dispersion with termination

- [ ] n(lambda) from a dispersion formula (Cauchy or Sellmeier). Write the source of the
  coefficients into `THESIS_NOTES.md`.
- [ ] `dielectric.cpp`: Fresnel and refraction per wavelength. Reflect branch: weight per
  wavelength = R(l_k) F(l_k) / F(l_hero). Refract branch: same idea with (1 - F).
- [ ] Terminate the secondary wavelengths when the path refracts through dispersive glass
  (they cannot follow the hero's direction). Compare with where pbrt-v4
  `DielectricMaterial::GetBxDF` does it, and decide which you want.

Tests:
- [ ] constant n gives exactly the step 2 image
- [ ] a glass prism or the glass bunny shows colour fringes in the caustic / behind the glass

## Step 4: MIS with the balance heuristic

- [ ] Track 4 pdf ratios r_k = p_k / p_hero along the path (start at 1, multiply per bounce).
- [ ] At the end: value_k = beta_k / average(r). (Why does p_hero never have to be computed?)
- [ ] Rough dielectric (`roughdielectric.cpp`) with dispersion: here the secondaries can follow,
  so they are not terminated and MIS does the work.

Tests:
- [ ] without dispersion, identical to step 2 (all r_k = 1)
- [ ] rough dispersive glass: less colour noise than with termination at the same spp

## Step 5: spectral SPPM

- [ ] Photons and visible points come from different paths with different wavelengths.
  How does a photon contribute to a visible point? Think first, then read how pbrt-v4
  `SPPMIntegrator` handles it.
- [ ] Glass bunny with dispersion: rainbow caustic.

---

## Thesis notes to keep up to date

- [ ] `THESIS_NOTES.md` section 2: Wilkie et al. and pbrt-v4 chapters as implemented by the author.
- [ ] Section 3: dispersion coefficients and their source.
- [ ] Section 6: remove "Update section 5 and section 2 when hero wavelength sampling ..." once done.
