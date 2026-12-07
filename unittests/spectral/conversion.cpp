#include <catch_amalgamated.hpp>

#include <lightwave/hwss.hpp>
#include <spectral/spectrum.hpp>
#include <spectral/uplifting.hpp>

#include <vector>

using namespace lightwave;

// clang-format off

/*
 * Tests for the conversion between colours and the 4 values of a path (spectrum <-> RGB, per wavelength set).
 *
 *   build/yoldas -d yes "[hwss][conversion]"
 *
 * One wavelength set only gives a noisy estimate of a colour, so every test averages the conversion over many
 * sets. The random numbers are spread evenly over [0, 1) (instead of drawn at random), which makes the result
 * deterministic and close to the true integral.
 */

namespace {

constexpr int NumSets = 4000;

/// the average of f(set) over wavelength sets whose heroes are spread evenly over the visible range
template <typename F> Color averageOverSets(F f) {
    Color sum(0.f);
    for (int i = 0; i < NumSets; i++)
        sum += f(HwssWavelengths::sampleUniform((i + 0.5f) / NumSets));
    return sum / float(NumSets);
}

const std::vector<Color> testColors = {
    Color(1.f, 1.f, 1.f), Color(0.5f, 0.5f, 0.5f), Color(0.9f, 0.f, 0.f), Color(0.f, 0.9f, 0.f),
    Color(0.f, 0.f, 0.9f), Color(0.8f, 0.4f, 0.1f), Color(0.2f, 0.6f, 0.7f),
};

} // namespace

TEST_CASE( "an illuminant converts back to its colour", "[hwss][conversion]" ) {
    for (const Color &rgb : testColors) {
        // lamps can be brighter than 1
        for (float brightness : { 1.f, 4.f }) {
            const Color expected = rgb * brightness;
            const Color result   = averageOverSets([&](const HwssWavelengths &lambda) {
                return spectrumToLinearSRGB(upliftIlluminant(expected, lambda), lambda);
            });
            INFO( "illuminant " << expected << " came back as " << result );
            for (int c = 0; c < 3; c++)
                CHECK( result[c] == Catch::Approx(expected[c]).margin(0.02f * std::max(1.f, brightness)) );
        }
    }
}

TEST_CASE( "an albedo under a white light converts back to its colour", "[hwss][conversion]" ) {
    for (const Color &rgb : testColors) {
        const Color result = averageOverSets([&](const HwssWavelengths &lambda) {
            return spectrumToLinearSRGB(upliftAlbedo(rgb, lambda) * upliftIlluminant(Color(1.f), lambda), lambda);
        });
        INFO( "albedo " << rgb << " came back as " << result );
        for (int c = 0; c < 3; c++)
            CHECK( result[c] == Catch::Approx(rgb[c]).margin(0.02f) );
    }
}

TEST_CASE( "terminated wavelengths do not change the colour", "[hwss][conversion]" ) {
    // after terminateSecondary only the hero contributes, with a pdf divided by 4: the estimate stays correct
    const Color rgb(0.8f, 0.4f, 0.1f);
    const Color result = averageOverSets([&](HwssWavelengths lambda) {
        lambda.terminateSecondary();
        return spectrumToLinearSRGB(upliftIlluminant(rgb, lambda), lambda);
    });
    INFO( "illuminant " << rgb << " came back as " << result );
    for (int c = 0; c < 3; c++)
        CHECK( result[c] == Catch::Approx(rgb[c]).margin(0.03f) );
}
