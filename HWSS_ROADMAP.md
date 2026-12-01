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

- [ ] **Wavelength set** (one per camera path): 4 wavelengths in nm and their 4 pdfs.
  - Sample the hero from one random number in [360, 830), add the other 3 at equal spacing, wrap
    around the range.
  - Where should the random number come from so the sampler stratifies the heroes?
  - A way to terminate the secondary wavelengths (look at what pbrt's `TerminateSecondary` does to
    the pdfs and why).
- [ ] **Spectrum values**: 4 floats with arithmetic (`+ - * /` with each other and with scalars),
  and a safe division for zero pdfs.
- [ ] Where do they live? (`src/spectral/` next to the existing files is a natural place.)

Look at: pbrt-v4 `SampledWavelengths::SampleUniform`, `TerminateSecondary`, `SecondaryTerminated`,
and `class SampledSpectrum` in `util/spectrum.h`.

Test (unit test in `unittests/spectral/`):
- [ ] all 4 wavelengths always inside [360, 830], also for u close to 0 and close to 1
- [ ] spacing between them is (830 - 360) / 4 up to the wrap
- [ ] after terminating, only the hero is left and the pdf compensation is what you expect

## Step 2: spectral path tracer, no dispersion

- [ ] Per-sample conversion: 4 values + wavelengths -> XYZ -> linear sRGB, returned from `Li`
  (your question-4 formula; compare with pbrt `PixelSensor::ToSensorRGB` afterwards).
- [ ] BSDFs take the wavelength set and return spectrum values instead of `Color`.
  Start with `diffuse.cpp`, then `conductor.cpp`, `dielectric.cpp` (constant n for now).
- [ ] Textures stay RGB. Uplift where they are used: reflectance/albedo/transmittance with
  `AlbedoSpectrum`, emission and light power with `IlluminantSpectrum`.
- [ ] Lights in `src/lights/` return spectrum values.
- [ ] No clamping anywhere; negative RGB values are allowed in the EXR.

Decide: what happens to `cameraSample.weight` in `src/core/integrator.cpp`?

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
