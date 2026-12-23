#include <lightwave.hpp>
#include <spectral/uplifting.hpp>

namespace lightwave
{

    class Diffuse : public Bsdf
    {
        ref<Texture> m_albedo;

    public:
        Diffuse(const Properties &properties)
        {
            m_albedo = properties.get<Texture>("albedo");
        }

        BsdfEval evaluate(const Point2 &uv, const Vector &wo,
                          const Vector &wi) const override
        {

            // check if incoming and outgoing are in the same hemisphere, if not,
            // invalid (for pathtracer test)
            if (Frame::sameHemisphere(wo, wi) == false)
            {
                return BsdfEval::invalid();
            }

            return {m_albedo->evaluate(uv) * Frame::absCosTheta(wi) * InvPi};
            // this is the frfr * |cosD|
        }

        SpectralBsdfEval evaluateSpectral(const Point2 &uv, const Vector &wo,
                                          const Vector &wi,
                                          const HwssWavelengths &lambda) const override
        {
            // check if incoming and outgoing are in the same hemisphere, if not,
            // invalid (for pathtracer test)
            if (Frame::sameHemisphere(wo, wi) == false)
            {
                return SpectralBsdfEval::invalid();
            }

            return {upliftAlbedo(m_albedo->evaluate(uv), lambda) *
                    Frame::absCosTheta(wi) * InvPi};
        }

        BsdfSample sample(const Point2 &uv, const Vector &wo,
                          Sampler &rng) const override
        {

            // vector v is the reflected vectore from the diffuse area
            Vector v = squareToCosineHemisphere(rng.next2D());

            // assignment_3 pathtracing_lights passed finally
            // add this, then the shadow around the lamp shown
            if (Frame::cosTheta(wo) <= 0)
            {
                return BsdfSample::invalid();
                // v.normalized() = -v.normalized();
                // try but doesnt work (for feedback)
            }

            ;
            return BsdfSample{v.normalized(), m_albedo->evaluate(uv)};
        }

        SpectralBsdfSample sampleSpectral(const Point2 &uv, const Vector &wo, const HwssWavelengths &lambda, Sampler &rng) const override
        {
            // same direction as the RGB thingy, hits the point and bounces off etc. just gotta do the spectral care thing
            // the weight is exactly the albedo ...
            // the cosine and 1/pi of the diffuse Bsdf cancel against the cosine weighted sampling
            // ... exactly the albedo, which is uplifted to a reflectance spectrum and read at the wavelengths of the path
            const BsdfSample sample = this->sample(uv, wo, rng);
            if (sample.isInvalid())
            {
                return SpectralBsdfSample::invalid();
            }
            return {sample.wi, upliftAlbedo(sample.weight, lambda)};
        }

        std::string toString() const override
        {
            return tfm::format(
                "Diffuse[\n"
                "  albedo = %s\n"
                "]",
                indent(m_albedo));
        }
    };

} // namespace lightwave

REGISTER_BSDF(Diffuse, "diffuse")
