#pragma once

#include <lightwave/color.hpp>
#include <lightwave/hwss.hpp>

namespace lightwave
{
    class Spectrum
    {
    public:
        Spectrum();
        ~Spectrum();
    };

    /**
     * @brief The CIE 1931 2-degree standard observer: the colour matching functions (x, y, z) at a
     * wavelength given in nanometres. Linearly interpolated between the samples of a table with 1 nm
     * spacing, and (0, 0, 0) outside of [LambdaMin, LambdaMax]. Note that y peaks at 1 for 555 nm.
     * @note The returned Color is only a container for three numbers, not an RGB color.
     */
    Color cie1931(float lambdaNm);

    /**
     * @brief Relative spectral power of the CIE standard illuminant D65 at a wavelength given in
     * nanometres, linearly interpolated, and 0 outside of [LambdaMin, LambdaMax]. Only ratios matter:
     * the absolute scale of your table is up to you, but use the same table everywhere.
     */
    float illuminantD65(float lambdaNm);

    /// @brief Converts CIE XYZ to linear sRGB (IEC 61966-2-1, D65 white point).
    Color xyzToLinearSRGB(const Color &xyz);

    /*
    @brief Converts the values of one path, one value per wavelength of the set,to linear sRGB
    The Monte Carlo estimate of the colour integral from one wavelength set:
    xyz = 1/N * sum_k values[k] * cie1931(lambda[k]) . Y_n
    terms of terminated have pdf 0 and contribute nothing DONT FORGET TO TAKE CARE !!!11!1!111!
    Y_n is from uplifting.hpp, illuminant uplifted
    */
    Color spectrumToLinearSRGB(const HwssValues &values, const HwssWavelengths &lambda);
}
