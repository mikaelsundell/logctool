// SPDX-License-Identifier: BSD-3-Clause
#include "colorspace.h"

#include <OpenColorIO/OpenColorIO.h>
#include <OpenImageIO/imagebuf.h>
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <random>
#include <stdexcept>

namespace OCIO = OCIO_NAMESPACE;

namespace {

void
require(bool condition, const std::string& message)
{
    if (!condition)
        throw std::runtime_error(message);
}

void
near(double actual, double expected, double tolerance, const std::string& message)
{
    require(std::isfinite(actual) && std::abs(actual - expected) <= tolerance,
            message + " (actual=" + std::to_string(actual) + ", expected=" + std::to_string(expected) + ")");
}

}  // namespace

int
main(int argc, char** argv)
{
    try {
        if (argc == 4 && std::string(argv[1]) == "--pixels") {
            OIIO::ImageBuf image(argv[2]);
            require(image.read(), "could not read pixel fixture: " + image.geterror());
            std::ifstream coordinates(argv[3]);
            require(bool(coordinates), "could not read sample coordinates");
            int x, y;
            bool first = true;
            std::cout << std::setprecision(10) << '[';
            while (coordinates >> x >> y) {
                float rgb[3] = { 0, 0, 0 };
                image.getpixel(x, y, rgb, 3);
                if (!first)
                    std::cout << ',';
                first = false;
                std::cout << '[' << rgb[0] << ',' << rgb[1] << ',' << rgb[2] << ']';
            }
            std::cout << "]\n";
            return 0;
        }
        if (argc == 5 && std::string(argv[1]) == "--pixel") {
            OIIO::ImageBuf image(argv[2]);
            require(image.read(), "could not read pixel fixture: " + image.geterror());
            float rgb[3] = { 0, 0, 0 };
            image.getpixel(std::stoi(argv[3]), std::stoi(argv[4]), rgb, 3);
            std::cout << std::setprecision(10) << '[' << rgb[0] << ',' << rgb[1] << ',' << rgb[2] << "]\n";
            return 0;
        }
        require(argc == 2, "usage: color_tests resources");
        const std::string configFile = std::string(argv[1]) + "/configs/studio-config-v4.0.0_aces-v2.0_ocio-v2.5.ocio";
        auto config = OCIO::Config::CreateFromFile(configFile.c_str());
        config->validate();
        using G = logc::Gamma;
        for (int ei : { 160, 200, 250, 320, 400, 500, 640, 800, 1000, 1280, 1600 }) {
            G gamma(G::Type::LogC3, ei);
            for (double x : { -.01, 0.0, .001, .005, .02, .18, 1.0, 46.08 })
                near(gamma.decode(gamma.encode(x)), x, 1e-10, "LogC3 round trip EI " + std::to_string(ei));
            near(gamma.encode(0), gamma.parameters().f, 1e-12, "LogC3 black");
        }
        near(G(G::Type::LogC3).encode(.18), .3910068, 1e-7, "LogC3 reference gray");
        bool invalid = false;
        try {
            G gamma(G::Type::LogC3, 123);
        } catch (const std::invalid_argument&) {
            invalid = true;
        }
        require(invalid, "unsupported EI must fail");
        G logc4(G::Type::LogC4);
        near(logc4.encode(0), 95.0 / 1023, 1e-12, "LogC4 black");
        near(logc4.encode(.18), .2783958365482653, 1e-12, "LogC4 reference gray");
        near(logc4.decode(1), 469.8, 1e-9, "LogC4 full signal");
        for (int ei : { 160, 200, 250, 320, 400, 500, 640, 800, 1000, 1280, 1600, 2000, 2560, 3200, 4800, 6400 }) {
            G gamma(G::Type::LogC4, ei);
            for (double x :
                 { -.1, -.0180571, -.0180569961199113, -.0180569, -.01, 0.0, .001, .18, 1.0, 46.08, 469.8 }) {
                near(gamma.decode(gamma.encode(x)), x, 1e-10, "LogC4 round trip");
                near(gamma.encode(x), logc4.encode(x), 1e-14, "LogC4 EI independence");
            }
        }
        auto curve4 = config->getProcessor("ARRI LogC4 - Curve", OCIO::TRANSFORM_DIR_INVERSE)
                          ->getOptimizedCPUProcessor(OCIO::OPTIMIZATION_LOSSLESS);
        for (double x : { -.1, -.0180571, -.0180569, 0.0, .18, 1.0, 46.08 }) {
            float rgb[3] = { float(x), float(x), float(x) };
            curve4->applyRGB(rgb);
            near(rgb[0], logc4.encode(x), 3e-7, "native LogC4 against OCIO curve");
        }
        // Native XYZ matrices are normalized from the published primary coordinates.
        // AWG3's published matrix is rounded to six decimal places; AWG4 is
        // published at high precision (ARRI LogC4 Specification, section 4.3.1).
        const double arriXYZ[2][3][3]
            = { { { .638008, .214704, .097744 }, { .291954, .823841, -.115795 }, { .002798, -.067034, 1.153294 } },
                { { .704858320407232064, .129760295170463003, .115837311473976537 },
                  { .254524176404027025, .781477732712002049, -.036001909116029039 },
                  { 0, 0, 1.089057750759878429 } } };
        for (int gamut = 0; gamut < 2; ++gamut) {
            logc::NativeGamut space(gamut ? logc::NativeGamut::Type::AWG4 : logc::NativeGamut::Type::AWG3);
            for (int basis = 0; basis < 3; ++basis) {
                float xyz[3] = { 0, 0, 0 };
                xyz[basis] = 1;
                space.toXYZ(xyz);
                for (int c = 0; c < 3; ++c)
                    near(xyz[c], arriXYZ[gamut][c][basis], gamut ? 6e-8 : 6e-7, "published native RGB-to-XYZ matrix");
                space.fromXYZ(xyz);
                for (int c = 0; c < 3; ++c)
                    near(xyz[c], c == basis ? 1 : 0, 2e-7, "native matrix inverse");
            }
            float range[3] = { -.1f, .18f, 46.08f };
            space.toXYZ(range);
            space.fromXYZ(range);
            for (int c = 0; c < 3; ++c)
                near(range[c], c == 0 ? -.1 : c == 1 ? .18 : 46.08, 8e-6, "native matrix negative/HDR round trip");
            float white[3] = { 1, 1, 1 };
            space.toXYZ(white);
            near(white[0], .3127 / .3290, 1e-7, "native D65 X");
            near(white[1], 1, 1e-7, "native D65 Y");
            near(white[2], (1 - .3127 - .3290) / .3290, 1e-7, "native D65 Z");
        }
        // Metadata-only gamuts retain their diagnostic luminance without exposing
        // any native color-conversion API. Check the standard published Y rows.
        const char* standardGamuts[] = { "Rec.709", "ACEScg", "ACES2065-1" };
        const double standardY[3][3] = { { .212639005871510, .715168678767756, .072192315360734 },
                                         { .272228716780915, .674081765811148, .053689517407937 },
                                         { .343966449765075, .728166096613486, -.072132546378561 } };
        for (int gamut = 0; gamut < 3; ++gamut) {
            const logc::ColorSpace metadata(standardGamuts[gamut]);
            for (int basis = 0; basis < 3; ++basis) {
                float rgb[3] = { 0, 0, 0 };
                rgb[basis] = 1;
                near(metadata.luminance(rgb), standardY[gamut][basis], 1e-14, "published diagnostic luminance");
            }
        }
        for (const auto& name : { "AWG3", "AWG4", "Rec.709", "ACEScg", "AP1", "ACES2065-1", "Cinema Gamut D55",
                                  "S-Gamut3", "S-Gamut3.Cine", "REDWideGamutRGB" }) {
            const logc::ColorSpace metadata(name);
            float white[3] = { 1, 1, 1 };
            near(metadata.luminance(white), 1, 1e-14, "diagnostic white normalization");
            require(metadata.chromaticities().size() == 8, "output chromaticity metadata");
        }
        // Native curves and linear ARRI outputs must never open the OCIO config.
        for (const auto& name : { "LogC3", "LogC4", "AWG3Linear", "AWG4Linear" }) {
            logc::ColorTransform native(name, "missing-config.ocio");
            require(native.isNative(), "ARRI output must use the native backend");
            float xyz[3] = { float(.18 * .3127 / .3290), .18f, float(.18 * (1 - .3127 - .3290) / .3290) };
            native.applyXYZ(xyz);
            const double expected = native.isLinear()
                                        ? .18
                                        : G(std::string(name) == "LogC3" ? G::Type::LogC3 : G::Type::LogC4).encode(.18);
            for (float value : xyz)
                near(value, expected, 2e-7, "native XYZ neutral gray");
            near(native.sceneLuminance(xyz), .18, 2e-7, "native decoded luminance");
            const bool awg4 = std::string(name) == "LogC4" || std::string(name) == "AWG4Linear";
            const G curve(awg4 ? G::Type::LogC4 : G::Type::LogC3);
            for (int basis = 0; basis < 3; ++basis) {
                float primaryXYZ[3];
                for (int c = 0; c < 3; ++c)
                    primaryXYZ[c] = static_cast<float>(arriXYZ[awg4 ? 1 : 0][c][basis]);
                native.applyXYZ(primaryXYZ);
                for (int c = 0; c < 3; ++c) {
                    const double linear = c == basis ? 1 : 0;
                    near(primaryXYZ[c], native.isLinear() ? linear : curve.encode(linear), awg4 ? 3e-7 : 6e-6,
                         "native XYZ primary, gamut and encoding: " + std::string(name));
                }
            }
        }
        // Compare all complete pairs, including saturated/negative samples, to
        // the pinned config. This catches accidental curve-only processing.
        for (const auto& e : logc::ColorTransform::encodings()) {
            logc::ColorTransform t(e.name, configFile);
            require(t.isNative()
                        == (e.name == "LogC3" || e.name == "LogC4" || e.name == "AWG3Linear" || e.name == "AWG4Linear"),
                    "correct processing backend");
            auto reference = config->getProcessor("Linear ARRI Wide Gamut 3", e.ocioName.c_str())
                                 ->getOptimizedCPUProcessor(OCIO::OPTIMIZATION_LOSSLESS);
            for (const auto& sample : { std::array<float, 3> { { .18f, .18f, .18f } },
                                        { { 1.f, 0.f, 0.f } },
                                        { { 0.f, 1.f, 0.f } },
                                        { { 0.f, 0.f, 1.f } },
                                        { { -.01f, .3f, 1.2f } },
                                        { { 46.08f, 46.08f, 46.08f } } }) {
                float actual[3] = { sample[0], sample[1], sample[2] },
                      expected[3] = { sample[0], sample[1], sample[2] };
                t.applyRGB(actual);
                reference->applyRGB(expected);
                for (int c = 0; c < 3; ++c)
                    near(actual[c], expected[c],
                         e.name == "LogC3" ? 5e-6 : std::max(3e-6, std::abs(double(expected[c])) * 3e-7),
                         "complete pair: " + e.name);
            }
            float neutral[3] = { .18f, .18f, .18f };
            t.applyRGB(neutral);
            near(t.sceneLuminance(neutral), .18, 2e-6, "decoded scene luminance: " + e.name);
        }
        // Independent, published ACES AP0->AP1 reference matrix checks the gamut path.
        const double ap0ToAp1[3][3] = { { 1.4514393161, -.2365107469, -.2149285693 },
                                        { -.0765537734, 1.1762296998, -.0996759264 },
                                        { .0083161484, -.0060324498, .9977163014 } };
        logc::ColorTransform ap0("ACES2065-1", configFile), ap1("ACEScg", configFile);
        for (int basis = 0; basis < 3; ++basis) {
            float a[3] = { 0, 0, 0 }, b[3] = { 0, 0, 0 };
            a[basis] = b[basis] = 1;
            ap0.applyRGB(a);
            ap1.applyRGB(b);
            for (int row = 0; row < 3; ++row) {
                double expected = 0;
                for (int c = 0; c < 3; ++c)
                    expected += ap0ToAp1[row][c] * a[c];
                near(b[row], expected, 2e-6, "AP0->AP1 reference matrix");
            }
        }
        for (const auto& name : { "Rec709Linear", "ACEScg", "ACES2065-1" }) {
            logc::ColorTransform linear(name, configFile);
            float values[3] = { -.1f, .18f, 46.08f };
            linear.applyRGB(values);
            require(*std::min_element(values, values + 3) < 0, "linear negative values preserved");
            require(*std::max_element(values, values + 3) > 1, "linear highlights preserved");
        }
        // Independent source-primary reference: ARRI's published AWG3 -> AP0 matrix.
        const double awgToAP0[3][3] = { { .680205505106279, .236136601606481, .0836578932872398 },
                                        { .0854149797421404, 1.01747087860704, -.102885858349182 },
                                        { .00205652166929683, -.0625625003847921, 1.06050597871549 } };
        for (int basis = 0; basis < 3; ++basis) {
            float rgb[3] = { 0, 0, 0 };
            rgb[basis] = 1;
            ap0.applyRGB(rgb);
            for (int c = 0; c < 3; ++c)
                near(rgb[c], awgToAP0[c][basis], 2e-6, "published AWG3 -> AP0 matrix");
        }
        // Floating-point scene-linear output must preserve HDR and negative values.
        logc::ColorTransform identity("AWG3Linear", configFile);
        float range[3] = { -.1f, .18f, 46.08f };
        identity.applyRGB(range);
        near(range[0], -.1, 1e-7, "negative linear RGB");
        near(range[2], 46.08, 3e-6, "HDR linear RGB");
        near(logc::ColorSpace("AWG4").luminance(std::array<float, 3> { { 1, 0, 0 } }.data()), .254524176404027, 1e-7,
             "published AWG4 luminance");
        std::cout << "Passed native LogC3/LogC4, complete OCIO pairs, gamut matrices and range checks\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
