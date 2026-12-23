#include <lightwave.hpp>
#include <spectral/spectrum.hpp>
#include <spectral/uplifting.hpp>
namespace lightwave
{

    class Pathtracer : public SamplingIntegrator
    {

        int m_depth;
        bool m_spectral;

    public:
        Pathtracer(const Properties &properties) : SamplingIntegrator(properties)
        {

            m_depth = properties.get<int>("depth", 2);
            m_spectral = properties.get<bool>("spectral", false);
        }

        Color Li(const Ray &ray, Sampler &rng) override
        {
            if (m_spectral)
            {
                return LiSpectral(ray, rng);
            }
            else
            {
                return LiRGB(ray, rng);
            }
        };

        Color LiRGB(const Ray &ray, Sampler &rng)
        {

            // NOT_IMPLEMENTED

            Intersection its;
            BsdfSample bsdf;
            Ray nextRay = ray; // updated iteratively when new bounce occurs

            Color weight = Color(1); //  keeps track the lights along the path
            Color accum = Color(0);  // the final accumulated color to return

            // iterate over all bounces
            for (int i = 0;; i++)
            {
                its = m_scene->intersect(nextRay, rng);

                Color hit = (weight * its.evaluateEmission().value);
                accum = accum + hit;

                if (i >= m_depth - 1)
                {
                    break;
                }

                // check if the scene has lights
                if (m_scene->hasLights())
                {

                    LightSample lightSample = m_scene->sampleLight(rng);

                    if (!lightSample.isInvalid())
                    {
                        if (!lightSample.light->canBeIntersected())
                        {

                            DirectLightSample directSample =
                                lightSample.light->sampleDirect(its.position, rng);

                            if (!directSample.isInvalid())
                            {

                                BsdfEval bsdfEval =
                                    its.evaluateBsdf(directSample.wi);

                                if (!bsdfEval.invalid())
                                {

                                    // create a ray from current intersection to
                                    // lightsource
                                    Ray shadowRay(its.position, directSample.wi);
                                    // check if intersection between current point
                                    // and lightsource is possible s.t. they are
                                    // visible by each other
                                    bool visible = !m_scene->intersect(
                                        shadowRay, directSample.distance, rng);

                                    if (visible)
                                    {
                                        Color total_weight =
                                            (weight * bsdfEval.value *
                                             directSample.weight) /
                                            lightSample.probability;
                                        accum += total_weight;
                                    }
                                }
                            }
                        }
                    }
                    // if lightSample can not be intersected
                }
                // object gets hit -> get bsdf sample and the emission value of the
                // hit object
                bsdf = its.sampleBsdf(rng);
                if (bsdf.isInvalid())
                {
                    return accum;
                }

                weight *= bsdf.weight;
                // sample invalid, return emission color

                // recursively from the current intersection to the next object or
                // to infinity
                nextRay = Ray(its.position, bsdf.wi);
            }

            return accum;
        }

        Color LiSpectral(const Ray &ray, Sampler &rng)
        {
            // one set of wavelengths per camera sample; the hero comes from the sampler,
            // so a stratifying sample also stratifies the heroes
            const HwssWavelengths lambda = HwssWavelengths::sampleUniform(rng.next());

            Intersection its;
            Ray nextRay = ray; // updated itervatively when new bounce occurs
            SpectralBsdfSample bsdf;

            // the same two quantities as in LiRGB, with one value per wavelengths instead of RGB
            HwssValues weight = HwssValues::white(); //  keeps track the lights along the path
            HwssValues accum = HwssValues::black();  // the final accumulated color to return

            // iterate over all bounces
            //  iterate over all bounces
            for (int i = 0;; i++)
            {
                its = m_scene->intersect(nextRay, rng);

                accum += weight * its.evaluateEmissionSpectral(lambda);

                if (i >= m_depth - 1)
                {
                    break;
                }

                // check if the scene has lights
                if (m_scene->hasLights())
                {
                    LightSample lightSample = m_scene->sampleLight(rng);
                    if (!lightSample.isInvalid())
                    {
                        if (!lightSample.light->canBeIntersected())
                        {
                            DirectLightSample directSample =
                                lightSample.light->sampleDirect(its.position, rng);

                            if (!directSample.isInvalid())
                            {

                                SpectralBsdfEval spectralBsdfEval =
                                    its.evaluateBsdfSpectral(directSample.wi, lambda);

                                if (!spectralBsdfEval.isInvalid())
                                {
                                    // create a ray from current intersection to
                                    // lightsource
                                    Ray shadowRay(its.position, directSample.wi);
                                    // check if intersection between current point
                                    // and lightsource is possible s.t. they are
                                    // visible by each other
                                    bool visible = !m_scene->intersect(
                                        shadowRay, directSample.distance, rng);

                                    if (visible)
                                    {
                                        // the light's weight is an RGB colour: turn it into one value per
                                        // wavelength, as an illuminant (a light emits, and can be brighter than 1)
                                        HwssValues lightWeight = upliftIlluminant(directSample.weight, lambda);
                                        HwssValues total_weight =
                                            (weight * spectralBsdfEval.value * lightWeight) /
                                            lightSample.probability;
                                        accum += total_weight;
                                    }
                                }
                            }
                            // if lightSample can not be intersected
                        }
                    }
                }

                bsdf = its.sampleBsdfSpectral(lambda, rng);
                if (bsdf.isInvalid())
                {
                    break;
                }

                weight *= bsdf.weight;
                // sample invalid, return emission color

                // recursively from the current intersection to the next object or
                // to infinity
                nextRay = Ray(its.position, bsdf.wi);
            }

            return spectrumToLinearSRGB(accum, lambda);
        }

        std::string toString() const override
        {
            return tfm::format(
                "Pathtracer[\n"
                "  sampler = %s,\n"
                "  image = %s,\n"
                "]",
                indent(m_sampler),
                indent(m_image));
        }
    };

} // namespace lightwave

REGISTER_INTEGRATOR(Pathtracer, "pathtracer")
