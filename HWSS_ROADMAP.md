# Hero wavelength spectral sampling: roadmap

Build it in this order. Every stage has a test, so a bug is found in the stage that caused it.
Tick the boxes as you go.

Main sources:
- A. Wilkie et al., "Hero Wavelength Spectral Sampling", EGSR 2014.
- pbrt-v4 book, chapter 4.6 (sampled spectra, wavelengths) and chapter 5.4 (film, sensor).
- pbrt-v4 source: `src/pbrt/util/spectrum.h`, `src/pbrt/bxdfs.h` / `bxdfs.cpp`,
  `src/pbrt/materials.h`, `src/pbrt/cpu/integrators.cpp`.

---

## Done

- [x] The two types (`include/lightwave/hwss.hpp`) and their unit test
- [x] Uplifting at a wavelength set, spectrum to linear sRGB, and their unit test
- [x] Spectral `sample` for the diffuse BSDF, `SpectralBsdfSample`
- [x] `LiSpectral` for scenes without lights; `tests/spectralPath/pathtracing_depth2` passes
- [x] `pathtracing_depth5` misses its limit slightly (0.000268 > 0.0002). Expected: products of
  spectra are not products of colours.
- [x] RGB rough dielectric corrected: Fresnel at the angle to the sampled microfacet normal, and
  G1(wi) on the reflection weight. (Before, it was up to 14% off at steep angles.)

## How to test any stage

- Render the same scene twice, `spectral="false"` and `"true"`, and compare in tev.
- **Grey test:** replace every colour in the scene by a grey value. Spectral and RGB must then agree
  (average within about 0.2%). If they do not, it is a bug.
- With colours, a small difference is expected, so the RGB reference tests often miss their
  signed-error limit by a little.
- `direct` scenes can be used by changing them to `pathtracer` with `depth="2"`.
- Do not use these as checks, their references do not match their scenes: `bunny_website` (reference
  has a plain 0.9 floor), `roughDielectric_reflect_bunny` and the two roughness 0.3 scenes in
  `tests/bsdfs_roughDielectric` (references are copies of other tests), `sppm/caustics/glass_bunny`
  (resolution). With roughness 0 the rough dielectric scenes pass.

---

## Stage A: light sampling

- [ ] `SpectralBsdfEval`, `Bsdf::evaluateSpectral`, `Intersection::evaluateBsdfSpectral`
- [ ] `Diffuse::evaluateSpectral`
- [ ] The light sampling block in `LiSpectral`

Think about first:
- Do the light classes need spectral versions? (Last sentence of the `IlluminantSpectrum` comment.)
- `upliftAlbedo(0.5 * c)` against `0.5 * upliftAlbedo(c)`: what does that mean for where you uplift?

Look at: pbrt-v4 `PathIntegrator::SampleLd`, `DiffuseBxDF::f`.

Done when:
- [ ] `area_lights/arealight_rect` and `arealight_sphere` pass with `spectral="true"`
- [ ] `practical_3/pathtracing_lights`: misses by a little (about 0.0005); its grey version matches RGB

## Stage B: the other materials

One at a time, in this order. Test each before the next.

- [ ] conductor
- [ ] dielectric (same ior for all wavelengths for now)
- [ ] rough conductor
- [ ] rough dielectric
- [ ] principled

Think about first:
- How do you avoid writing the geometry of each material twice (once for `Color`, once for
  `HwssValues`)? What is really the only difference between the two?
- Dielectric: the weight can be larger than 1. What happens if you uplift the finished weight?
- Principled: which numbers decide the lobe choice, and should they depend on the wavelengths?

Look at: pbrt-v4 `ConductorBxDF`, `DielectricBxDF::Sample_f`.

Done when:
- [ ] All RGB tests still pass (your RGB images should not change beyond float rounding)
- [ ] Grey versions of the material scenes match RGB
- [ ] Coloured: `principled_envmap` and `principled_light` pass; the others miss by a little
  (0.0002 to 0.001)
- [ ] `dielectric_refraction` comes out clearly darker in red (about 0.9 of RGB over the image).
  Work out why for the thesis: integrate light times filter over all wavelengths and compare with
  the RGB product.

## Stage C: dispersion

- [ ] n(lambda) from Cauchy's equation, as an optional dielectric parameter (0 = off). Choose it so
  that the `ior` in a scene file still means something. Write the source of your coefficients into
  `THESIS_NOTES.md` (BK7, SF10: check against a glass catalogue).
- [ ] Smooth dielectric: direction from the hero. On reflection, what weight does each wavelength get?
  (It was sampled with the hero's probability.) On refraction, terminate the secondaries.
- [ ] Rough dielectric: the same. The Fresnel term is now taken at the angle to the microfacet
  normal, so for wavelength k it is that term with eta_k. Is your fallback for a failed refraction
  still reachable?
- [ ] What has to change so that a BSDF can terminate wavelengths?
- [ ] A scene to look at: a glass sphere in front of a black and white emitting checkerboard
  (`cauchyB` around 0.03 um^2 is exaggerated but easy to see).

Look at: pbrt-v4 `DielectricMaterial::GetBxDF`, `SampledWavelengths::TerminateSecondary`.

Done when:
- [ ] Dispersion off: the same image as stage B
- [ ] Dispersion nearly off (1e-7): same average as off, within noise (this tests the new code path)
- [ ] Strong dispersion: same average as a **one-wavelength reference**, made by temporarily calling
  `terminateSecondary()` at the start of every path and using many samples
- [ ] Coloured fringes at the edges seen through the sphere

## Stage D: MIS over the wavelengths (balance heuristic)

- [ ] A sample also returns p_k / p_hero for its direction
- [ ] The path keeps the product of these ratios; each contribution is divided by their average
- [ ] Smooth dielectric: what are the ratios on reflection and on refraction? Do you still need to
  terminate?
- [ ] Rough dielectric: all four can follow. Which microfacet normal would wavelength k need to
  refract wo into the same wi? When is there none? (Walter et al. 2007, and `detRefraction` in
  `microfacet.hpp`.) Its Fresnel term uses the angle between wo and that wavelength's own normal.

Think about first:
- Why can the hero's own density be left out of the whole calculation?
- Why can the average of the ratios never be 0?

Look at: the paper; `r_u` in pbrt-v4 `VolPathIntegrator::Li`.

Done when:
- [ ] Dispersion off: identical to stage C
- [ ] Same averages as the one-wavelength reference (switch MIS off in that reference mode). For
  smooth glass, put a light behind the camera, otherwise the reflection branch is never tested.
- [ ] Less colour noise on rough dispersive glass than stage C at the same sample count (about half).
  Measure noise from two renders with different seeds: std of (a - b) / sqrt(2).

## Stage E: spectral SPPM

- [ ] A `spectral` switch for the SPPM integrator
- [ ] Decide first: photons and visible points come from different paths. Which wavelengths may meet?
  Then read how pbrt-v4 `SPPMIntegrator::Render` picks them.
- [ ] Wavelengths change between iterations. In which colour space can you accumulate the flux, and
  where does the camera throughput go?
- [ ] What is the pdf ratio of a path that is half camera path and half photon path?
- [ ] Russian roulette: it must take the same decision for all four wavelengths. On what quantity?

Done when:
- [ ] RGB SPPM tests unchanged
- [ ] Grey box: spectral SPPM matches RGB SPPM (`sppm/small`, within about 0.1%)
- [ ] Coloured box: spectral/RGB is the same for SPPM and for the path tracer
  (about 1.005 / 0.999 / 0.995 for red / green / blue)
- [ ] Glass with dispersion shows a rainbow caustic

Do not chase this one: with one wavelength set per iteration, colours keep a sampling error until
there are many iterations. A one-wavelength reference with 256 iterations is about 2.7% too red for
a white light (1024 iterations: 0.7%). You can compute this without rendering, by running only the
colour conversion over your sequence of wavelength sets.

## Stage F: results for the thesis

- [ ] RGB against spectral on a saturated scene, with the explanation
- [ ] Dispersion: termination against MIS, equal samples, noise numbers
- [ ] Spectral SPPM caustic with dispersion
- [ ] Render times, RGB against spectral

---

## Thesis notes to keep up to date

- [ ] `THESIS_NOTES.md` section 2: Wilkie et al. and the pbrt-v4 chapters, as implemented
- [ ] Section 3: dispersion coefficients and their source
- [ ] Section 5: how each part was written
- [ ] Section 6: remove "Update section 5 and section 2 when hero wavelength sampling ..." once done
