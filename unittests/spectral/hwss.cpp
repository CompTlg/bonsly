#include <catch_amalgamated.hpp>

#include <lightwave/hwss.hpp>

#include <cmath>
#include <vector>

using namespace lightwave;

// clang-format off

/*
 * Tests for the hero wavelength set (include/lightwave/hwss.hpp).
 *
 *   build/yoldas -d yes "[hwss]"
 */

namespace {

/// u that puts the hero at the given wavelength
float uForHero(float lambda) { return (lambda - LambdaMin) / LambdaRange; }

/// a spread of u values, including both ends of [0, 1)
std::vector<float> testUs() {
    std::vector<float> us = { 0.f, std::nextafter(1.f, 0.f) };
    for (int i = 1; i < 100; i++)
        us.push_back(i / 100.f);
    return us;
}

} // namespace

TEST_CASE( "wavelengths are spread from the hero", "[hwss]" ) {
    const auto set = HwssWavelengths::sampleUniform(uForHero(700.f));
    const float expected[] = { 700.f, 817.5f, 465.f, 582.5f };
    for (int k = 0; k < 4; k++)
        CHECK( set[k] == Catch::Approx(expected[k]).margin(1e-3) );
}

TEST_CASE( "wavelengths stay in the visible range and are equally spaced", "[hwss]" ) {
    for (float u : testUs()) {
        const auto set = HwssWavelengths::sampleUniform(u);
        INFO( "u = " << u << ", " << set );
        for (int k = 0; k < 4; k++) {
            CHECK( set[k] >= LambdaMin );
            CHECK( set[k] <= LambdaMax );

            // distance to the next one, going around the circle of length LambdaRange
            float step = set[(k + 1) % 4] - set[k];
            if (step < 0)
                step += LambdaRange;
            CHECK( step == Catch::Approx(WavelengthDistance).margin(1e-3) );
        }
    }
}

TEST_CASE( "pdfs are uniform over the visible range", "[hwss]" ) {
    const auto pdf = HwssWavelengths::sampleUniform(0.3f).pdf();
    for (int k = 0; k < 4; k++) {
        CHECK( pdf[k] == Catch::Approx(1.f / 470.f) );
        CHECK( pdf[k] * LambdaRange == Catch::Approx(1.f) ); // a density integrates to 1
    }
}

TEST_CASE( "terminating the secondary wavelengths", "[hwss]" ) {
    auto set = HwssWavelengths::sampleUniform(uForHero(700.f));
    const float heroPdf = set.pdf()[0];
    CHECK_FALSE( set.secondaryTerminated() );

    set.terminateSecondary();
    CHECK( set.secondaryTerminated() );
    CHECK( set.pdf()[0] == Catch::Approx(heroPdf / 4) );
    for (int k = 1; k < 4; k++)
        CHECK( set.pdf()[k] == 0.f );

    SECTION( "the wavelengths themselves do not change" ) {
        CHECK( set[0] == Catch::Approx(700.f).margin(1e-3) );
        CHECK( set[2] == Catch::Approx(465.f).margin(1e-3) );
    }

    SECTION( "calling it twice changes nothing" ) {
        set.terminateSecondary();
        CHECK( set.pdf()[0] == Catch::Approx(heroPdf / 4) );
    }

    SECTION( "the average over the 4 components still gives the hero's full estimate" ) {
        // after termination only the hero contributes; dividing its pdf by 4 cancels the 1/4 of the average
        const HwssValues L(2.f, 5.f, 7.f, 11.f);
        CHECK( safeDiv(L, set.pdf()).average() == Catch::Approx(L[0] / heroPdf) );
    }
}

TEST_CASE( "safe division", "[hwss]" ) {
    const HwssValues a(1.f, 2.f, 3.f, 4.f);
    const HwssValues b(2.f, 0.f, 1.f, 0.f);
    const HwssValues q = safeDiv(a, b);
    CHECK( q[0] == 0.5f );
    CHECK( q[1] == 0.f );
    CHECK( q[2] == 3.f );
    CHECK( q[3] == 0.f );
    CHECK( std::isfinite(q) );
}
