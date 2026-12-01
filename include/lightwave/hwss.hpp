/**
 * @file hwss.hpp
 * @brief Contains the Hwss class, used to represent and work with hero wavelength spectral sampling.
 */

#pragma once

#include <lightwave/math.hpp>

#include <array>
#include <ostream>

namespace lightwave
{

#define BUILD(expr)                                \
    HwssValues result;                             \
    for (int i = 0; i < result.NumComponents; i++) \
        result[i] = expr;                          \
    return result;

    /// @brief Represents hero wavelength spectral sampling stuff.
    class HwssValues
    {
    public:
        static constexpr int NumComponents = 4;

    private:
        /// @brief Contains the wavelength value calculation spectrum set components of this color, in sequence hero, 1, 2, 3.
        std::array<float, NumComponents> m_wavespectrumset;

    public:
        /// @brief Create black color.
        HwssValues() { std::fill(m_wavespectrumset.begin(), m_wavespectrumset.end(), 0.0f); }
        /// @brief Create gray color with brightness @c v .
        explicit HwssValues(float v) { std::fill(m_wavespectrumset.begin(), m_wavespectrumset.end(), v); }

        /// @brief Create color with the provided wavelength values.
        HwssValues(float w0, float w1, float w2, float w3) : m_wavespectrumset({w0, w1, w2, w3}) {}

        /// @brief Returns an array of the wavelength values of this color, in that
        /// sequence.
        const std::array<float, 4> &data() const { return m_wavespectrumset; }
        /// @brief Returns an array of the wavelength values of this color that can be
        /// modified, in that sequence.
        std::array<float, 4> &data() { return m_wavespectrumset; }

        /// @brief Access a component of this color, with an index either 0 (red), 1
        /// (green), or 2 (blue).
        const float &operator[](int i) const { return m_wavespectrumset[i]; }
        /// @brief Access a component of this color that can be modified, with an
        /// index either 0 (red), 1 (green), or 2 (blue).
        float &operator[](int i) { return m_wavespectrumset[i]; }

        /// @brief Get the hero wavelength component of this color.
        const float &hero() const { return m_wavespectrumset[0]; }
        /// @brief Get the first wavelength component of this color.
        const float &w1() const { return m_wavespectrumset[1]; }
        /// @brief Get the second wavelength component of this color.
        const float &w2() const { return m_wavespectrumset[2]; }
        /// @brief get the third wavelength of this set
        const float &w3() const { return m_wavespectrumset[3]; }

        /// @brief Get the hero wavelength component of this color that can be modified.
        float &hero() { return m_wavespectrumset[0]; }
        /// @brief Get the first wavelength component of this color that can be modified.
        float &w1() { return m_wavespectrumset[1]; }
        /// @brief Get the second wavelength component of this color that can be modified.
        float &w2() { return m_wavespectrumset[2]; }
        /// @brief Get the third wavelength component of this color that can be modified.
        float &w3() { return m_wavespectrumset[3]; }

        /// @brief Multiply all color components by a given scalar.
        friend HwssValues operator*(float a, const HwssValues &b) { BUILD(a * b[i]) }
        /// @brief Multiply all color components by a given scalar.
        friend HwssValues operator*(const HwssValues &a, float b) { BUILD(a[i] * b) }
        /// @brief Divide all color components by a given scalar.
        friend HwssValues operator/(const HwssValues &a, float b)
        {
            BUILD(a[i] / b);
        }
        /// @brief Add two colors component-wise.
        friend HwssValues operator+(const HwssValues &a, const HwssValues &b)
        {
            BUILD(a[i] + b[i])
        }
        /// @brief Subtract two colors component-wise.
        friend HwssValues operator-(const HwssValues &a, const HwssValues &b)
        {
            BUILD(a[i] - b[i])
        }
        /// @brief Multiply two colors component-wise.
        friend HwssValues operator*(const HwssValues &a, const HwssValues &b)
        {
            BUILD(a[i] * b[i])
        }
        /// @brief Divide two colors component-wise.
        friend HwssValues operator/(const HwssValues &a, const HwssValues &b)
        {
            BUILD(a[i] / b[i])
        }

        /// @brief Returns the component-wise maximum of two colors.
        friend HwssValues max(const HwssValues &a, const HwssValues &b)
        {
            BUILD(std::max(a[i], b[i]))
        }
        /// @brief Returns the component-wise minimum of two colors.
        friend HwssValues min(const HwssValues &a, const HwssValues &b)
        {
            BUILD(std::min(a[i], b[i]))
        }

        /// @brief Clamps each component to lie in the range 0 to 1.
        friend HwssValues saturate(const HwssValues &a) { BUILD(saturate(a[i])) }

        /// @brief Divides component-wise, but gives 0 where the divisor is 0 (the pdfs of terminated
        /// wavelengths). Everywhere else use the normal operator/, so that a division by 0 shows up.
        friend HwssValues safeDiv(const HwssValues &a, const HwssValues &b)
        {
            BUILD(b[i] != 0.f ? a[i] / b[i] : 0.f)
        }

        /// @brief Multiplies the spectrum by a scalar.
        auto operator*=(const float &other) { return *this = *this * other; }
        /// @brief Divides the spectrum by a scalar.
        auto operator/=(const float &other) { return *this = *this / other; }
        /// @brief Adds another spectrum component-wise.
        auto operator+=(const HwssValues &other) { return *this = *this + other; }
        /// @brief Subtracts another spectrum component-wise.
        auto operator-=(const HwssValues &other) { return *this = *this - other; }
        /// @brief Multiplies another spectrum component-wise.
        auto operator*=(const HwssValues &other) { return *this = *this * other; }
        /// @brief Divides another spectrum component-wise.
        auto operator/=(const HwssValues &other) { return *this = *this / other; }

        /// @brief Checks whether two spectra are exactly identical.
        bool operator==(const HwssValues &other) const { return m_wavespectrumset == other.m_wavespectrumset; }
        /// @brief Checks whether two spectra are not exactly identical.
        bool operator!=(const HwssValues &other) const { return m_wavespectrumset != other.m_wavespectrumset; }

        /// @brief Returns the arithmetic average of the components of this spectrum.
        float average() const { return (1 / 4.f) * (hero() + w1() + w2() + w3()); }

        /// @brief Creates black spectrum (i.e., all components 0).
        static HwssValues black() { return HwssValues(0); }
        /// @brief Creates white spectrum (i.e., all components 1).
        static HwssValues white() { return HwssValues(1); }
    };

    /// @brief The visible range used for all spectral computations, in nanometres.
    inline constexpr float LambdaMin = 360.f;
    inline constexpr float LambdaMax = 830.f;
    inline constexpr float LambdaRange = LambdaMax - LambdaMin;
    inline constexpr float WavelengthDistance = LambdaRange / HwssValues::NumComponents;
    inline constexpr float WavelengthInitialPDF = 1.0f / LambdaRange;

    class HwssWavelengths
    {
    public:
        static constexpr int NumComponents = HwssValues::NumComponents;

    private:
        /// @brief Contains the wavelength value calculation spectrum set components of this color, in sequence hero, 1, 2, 3.
        std::array<float, NumComponents> m_wavelengths;
        std::array<float, NumComponents> m_wavepdfs;

        std::array<float, NumComponents> wavelengthInitializer(float hero) const
        {
            std::array<float, NumComponents> wavelengths;
            for (int i = 0; i < NumComponents; i++)
            {
                wavelengths[i] = hero + i * WavelengthDistance;
                if (wavelengths[i] > LambdaMax)
                    wavelengths[i] -= LambdaRange;
            }
            return wavelengths;
        }

        std::array<float, NumComponents> wavelengthPDFInitializer() const
        {
            std::array<float, NumComponents> wavepdfs;
            for (int i = 0; i < NumComponents; i++)
                wavepdfs[i] = WavelengthInitialPDF;
            return wavepdfs;
        }

        /// @brief Creates the set for a given hero wavelength (in nm). Private: use sampleUniform.
        HwssWavelengths(float hero) : m_wavelengths(wavelengthInitializer(hero)), m_wavepdfs(wavelengthPDFInitializer()) {}

    public:
        /// @brief Creates a set from a uniform random number u in [0, 1): the hero is placed at
        /// LambdaMin + u * LambdaRange, the others follow at equal spacing (wrapping around).
        static HwssWavelengths sampleUniform(float u)
        {
            return HwssWavelengths(LambdaMin + u * LambdaRange);
        }

        /// @brief Wavelength k in nm (0 is the hero). Read-only: the wavelengths of a path never change.
        float operator[](int k) const { return m_wavelengths[k]; }

        /// @brief The pdfs of the wavelengths, as values so that a spectrum can be divided by them.
        HwssValues pdf() const
        {
            return HwssValues(m_wavepdfs[0], m_wavepdfs[1], m_wavepdfs[2], m_wavepdfs[3]);
        }

        /// @brief Drops the secondary wavelengths, for when they cannot follow the hero's path
        /// (e.g. refraction through dispersive glass). Their pdfs become 0, and the hero's pdf is
        /// divided by NumComponents: the final average over all components then still contains
        /// the hero's full contribution. Calling it again has no effect.
        void terminateSecondary()
        {
            if (secondaryTerminated())
                return;
            for (int i = 1; i < NumComponents; i++)
                m_wavepdfs[i] = 0.f;
            m_wavepdfs[0] /= NumComponents;
        }

        /// @brief Whether the secondary wavelengths have been terminated.
        bool secondaryTerminated() const
        {
            for (int i = 1; i < NumComponents; i++)
                if (m_wavepdfs[i] != 0.f)
                    return false;
            return true;
        }

        /// @brief Print the wavelengths (in nm) and their pdfs to an output stream.
        friend std::ostream &operator<<(std::ostream &os, const HwssWavelengths &set)
        {
            os << "HwssWavelengths[lambda = (";
            for (int i = 0; i < NumComponents; i++)
                os << (i ? ", " : "") << set.m_wavelengths[i];
            os << "), pdf = (";
            for (int i = 0; i < NumComponents; i++)
                os << (i ? ", " : "") << set.m_wavepdfs[i];
            os << ")]";
            return os;
        }
    };

    /// @brief Linearly blend between two spectra @c a (t = 0) and @c b (t = 1).
    static HwssValues lerp(const HwssValues &a, const HwssValues &b, float t)
    {
        return a * (1 - t) + b * t;
    }

#undef BUILD

    /// @brief Print a given spectrumvalue to an output stream.
    static std::ostream &operator<<(std::ostream &os, const HwssValues &spectrumvalue)
    {
        os << "HwssValues[" << spectrumvalue.hero() << ", " << spectrumvalue.w1() << ", " << spectrumvalue.w2() << ", " << spectrumvalue.w3()
           << "]";
        return os;
    }

} // namespace lightwave

namespace std
{

    /// @brief Checks whether all components of the color are finite.
    static bool isfinite(const lightwave::HwssValues &c)
    {
        for (int chan = 0; chan < c.NumComponents; chan++)
            if (!std::isfinite(c[chan]))
                return false;
        return true;
    }

} // namespace std
