/**
 * @file bsdf.hpp
 * @brief Contains the Bsdf interface and related structures.
 */

#pragma once

#include <lightwave/color.hpp>
#include <lightwave/core.hpp>
#include <lightwave/hwss.hpp>
#include <lightwave/math.hpp>

namespace lightwave
{

    /// @brief The result of sampling a material using @ref Bsdf::sample .
    struct BsdfSample
    {
        /// @brief The direction vector, pointing away from the surface.
        Vector wi;
        /// @brief The weight of the sample, given by @code cos(theta) * B(wi, wo) /
        /// p(wi) @endcode
        Color weight;

        /// @brief Return an invalid sample, used to denote that sampling has
        /// failed.
        static BsdfSample invalid()
        {
            return {
                .wi = Vector(0),
                .weight = Color(0),
            };
        }

        /// @brief Tests whether the sample is invalid (i.e., sampling has failed).
        bool isInvalid() const
        {
            return weight == Color(0);
        }
        explicit operator bool() const { return !isInvalid(); }
    };

    ///@brief The result of sampling a material using @ref Bsdf::sampleSpectral,
    /// but with one weight per wavelength of the path
    struct SpectralBsdfSample
    {
        /// @brief the direction vector, pointing away from the surface
        Vector wi;
        /// @brief the weight of the sample for each wavelength of the path, given by
        /// @code cos(theta) * B(wi, wo) / p(wi) @endcode
        HwssValues weight;
        /// @brief Return an invalid sample, used to denote that sampling has failed
        static SpectralBsdfSample invalid()
        {
            return {
                .wi = Vector(0),
                .weight = HwssValues(0),
            };
        }

        /// @brief Tests whether the sample is invalid (i.e., sampling has failed)
        bool isInvalid() const
        {
            return weight == HwssValues(0);
        }
        explicit operator bool() const { return !isInvalid(); }
    };

    /// @brief The result of evaluating a material using @ref Bsdf::evaluate .
    struct BsdfEval
    {
        /// @brief The value of the Bsdf, given by @code cos(theta) * B(wi, wo)
        /// @endcode
        Color value;

        /// @brief Indicates that the Bsdf is zero for the given pair of directions.
        static BsdfEval invalid()
        {
            return {
                .value = Color(0),
            };
        }

        bool isInvalid() const { return value == Color(0); }
        explicit operator bool() const { return !isInvalid(); }
    };

    /// @brief The result of evaluating a material using @ref Bsdf::evaluateSpectral,
    struct SpectralBsdfEval
    {
        /// @brief The value of the Bsdf for each wavelength of the path, given by
        /// @code cos(theta) * B(wi, wo) @endcode
        HwssValues value;

        /// @brief Indicates that the Bsdf is zero for the given pair of directions.
        static SpectralBsdfEval invalid()
        {
            return {
                .value = HwssValues(0),
            };
        }

        bool isInvalid() const { return value == HwssValues(0); }
        explicit operator bool() const { return !isInvalid(); }
    };

    /// @brief A Bsdf, representing the scattering distribution of a surface.
    class Bsdf : public Object
    {
    public:
        /**
         * @brief Evaluates the Bsdf (including the cosine term) for a given pair
         * of directions in local coordinates (i.e., the normal is assumed to be
         * [0,0,1]).
         * @param uv The texture coordinates of the surface.
         * @param wo The outgoing direction light is scattered in, pointing away
         * from the surface, in local coordinates.
         * @param wi The incoming direction light comes from, pointing away
         * from the surface, in local coordinates.
         */
        virtual BsdfEval evaluate(const Point2 &uv, const Vector &wo,
                                  const Vector &wi) const
        {
            NOT_IMPLEMENTED
        }

        virtual SpectralBsdfEval evaluateSpectral(const Point2 &uv, const Vector &wo,
                                                  const Vector &wi, const HwssWavelengths &lambda) const
        {
            NOT_IMPLEMENTED
        }
        /**
         * @brief Samples a direction according to the distribution of the Bsdf in
         * local coordinates (i.e., the normal is assumed to be [0,0,1]).
         * @note Can also produce invalid samples in case sampling fails (use @ref
         * BsdfSample::isInvalid() to check for this).
         * @param uv The texture coordinates of the surface.
         * @param wo The outgoing direction light is scattered in, pointing away
         * from the surface, in local coordinates.
         * @param rng A random number generator used to steer the sampling.
         */
        virtual BsdfSample sample(const Point2 &uv, const Vector &wo,
                                  Sampler &rng) const = 0;

        /*
        @brief Like @ref sample, for a path that carries 4 wavelengths of @c lambda : the weight has one value per wavelength
        Is not pure virtual, ai helped with that, so that Bsdfs that have not been converted yet still compile
        (they stop with an error if a spectral path reaches them)
        */
        virtual SpectralBsdfSample sampleSpectral(const Point2 &uv, const Vector &wo,
                                                  const HwssWavelengths &lambda, Sampler &rng) const
        {
            NOT_IMPLEMENTED
        }
        /**
         * @brief Whether the Bsdf is a perfectly specular (delta) distribution, i.e.
         * it only scatters into single directions (perfect mirror, smooth glass).
         * For such a Bsdf, @ref evaluate is always zero, so it can only be handled
         * by following @ref sample (e.g. SPPM continues camera paths through it
         * instead of placing a visible point on it).
         */
        virtual bool isDelta() const { return false; }
    };

} // namespace lightwave
