#include <lightwave.hpp>
#include <spectral/uplifting.hpp>

namespace lightwave
{

    class Conductor : public Bsdf
    {
        ref<Texture> m_reflectance;

    public:
        Conductor(const Properties &properties)
        {
            m_reflectance = properties.get<Texture>("reflectance");
        }

        BsdfEval evaluate(const Point2 &uv, const Vector &wo,
                          const Vector &wi) const override
        {
            // the probability of a light sample picking exactly the direction `wi'
            // that results from reflecting `wo' is zero, hence we can just ignore
            // that case and always return black
            return BsdfEval::invalid();
        }

        SpectralBsdfEval evaluateSpectral(const Point2 &uv, const Vector &wo,
                                          const Vector &wi, const HwssWavelengths &lambda) const override
        {
            // the probability of a light sample picking exactly the direction `wi'
            // that results from reflecting `wo' is zero, hence we can just ignore
            // that case and always return black
            return SpectralBsdfEval::invalid();
        }

        BsdfSample sample(const Point2 &uv, const Vector &wo,
                          Sampler &rng) const override
        {
            Vector wi = reflect(wo, Vector(0, 0, 1));
            return BsdfSample{wi, m_reflectance->evaluate(uv)};
        }

        SpectralBsdfSample sampleSpectral(const Point2 &uv, const Vector &wo,
                                          const HwssWavelengths &lambda, Sampler &rng) const override
        {
            Vector wi = reflect(wo, Vector(0, 0, 1));
            return SpectralBsdfSample{wi, upliftAlbedo(m_reflectance->evaluate(uv), lambda)};
        }

        // a perfect mirror only reflects into a single direction
        bool isDelta() const override { return true; }

        std::string toString() const override
        {
            return tfm::format(
                "Conductor[\n"
                "  reflectance = %s\n"
                "]",
                indent(m_reflectance));
        }
    };

} // namespace lightwave

REGISTER_BSDF(Conductor, "conductor")
