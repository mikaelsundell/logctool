// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2022 - present Mikael Sundell.

#include "colorspace.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace OCIO = OCIO_NAMESPACE;

namespace logc {
namespace {

    struct GamutDefinition {
        const char* name;
        std::array<double, 8> xy;
        // Y coefficients at the declared white, not a color-conversion matrix.
        std::array<double, 3> luminance;
    };

    const GamutDefinition nativeDefinitions[]
        = { { "AWG3",
              { { .684, .313, .221, .848, .0861, -.102, .3127, .3290 } },
              { { 0.29195377899971647, 0.82384104151069104, -0.11579482051040747 } } },
            { "AWG4",
              { { .7347, .2653, .1424, .8576, .0991, -.0308, .3127, .3290 } },
              { { 0.25452417640402697, 0.78147773271200205, -0.036001909116029039 } } } };

    // These definitions are only for EXR metadata and decoded exposure diagnostics.
    // Conversion into these gamuts/encodings remains the OCIO processor's job.
    const GamutDefinition ocioOutputMetadata[]
        = { { "Rec.709",
              { { .64, .33, .30, .60, .15, .06, .3127, .3290 } },
              { { 0.21263900587151033, 0.71516867876775603, 0.072192315360733714 } } },
            { "ACEScg",
              { { .713, .293, .165, .830, .128, .044, .32168, .33767 } },
              { { 0.27222871678091454, 0.67408176581114843, 0.053689517407937051 } } },
            { "ACES2065-1",
              { { .7347, .2653, 0, 1, .0001, -.077, .32168, .33767 } },
              { { 0.34396644976507507, 0.72816609661348575, -0.072132546378560786 } } },
            { "Cinema Gamut D55",
              { { .740, .270, .170, 1.140, .080, -.100, .33242, .34743 } },
              { { 0.26996516404186338, 0.84385328412523408, -0.11381844816709752 } } },
            { "S-Gamut3",
              { { .730, .280, .140, .855, .100, -.050, .3127, .3290 } },
              { { 0.27097967081349217, 0.78660641122090558, -0.057586082034397613 } } },
            { "S-Gamut3.Cine",
              { { .766, .275, .225, .800, .089, -.087, .3127, .3290 } },
              { { 0.21507582011558743, 0.88506850174372831, -0.10014432185931582 } } },
            { "REDWideGamutRGB",
              { { .780308, .304253, .121595, 1.493994, .095612, -.084589, .3127, .3290 } },
              { { 0.28669409949993485, 0.84297913401697555, -0.12967323351691032 } } } };

    const GamutDefinition& definition(const std::string& name)
    {
        const std::string canonical = name == "AP1" ? "ACEScg" : name;
        for (const auto& entry : nativeDefinitions)
            if (canonical == entry.name)
                return entry;
        for (const auto& entry : ocioOutputMetadata)
            if (canonical == entry.name)
                return entry;
        throw std::invalid_argument("unsupported gamut: " + name);
    }

    NativeGamut::Matrix inverse(const NativeGamut::Matrix& matrix)
    {
        double m[3][6];
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 6; ++c)
                m[r][c] = c < 3 ? matrix[r * 3 + c] : double(c - 3 == r);
        for (int i = 0; i < 3; ++i) {
            int pivot = i;
            for (int r = i + 1; r < 3; ++r)
                if (std::abs(m[r][i]) > std::abs(m[pivot][i]))
                    pivot = r;
            if (std::abs(m[pivot][i]) < 1e-15)
                throw std::invalid_argument("singular RGB primary matrix");
            for (int c = 0; c < 6; ++c)
                std::swap(m[i][c], m[pivot][c]);
            const double divisor = m[i][i];
            for (int c = 0; c < 6; ++c)
                m[i][c] /= divisor;
            for (int r = 0; r < 3; ++r)
                if (r != i) {
                    const double scale = m[r][i];
                    for (int c = 0; c < 6; ++c)
                        m[r][c] -= scale * m[i][c];
                }
        }
        NativeGamut::Matrix result;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                result[r * 3 + c] = m[r][c + 3];
        return result;
    }

    void applyMatrix(const NativeGamut::Matrix& matrix, float* rgb)
    {
        const double r = rgb[0], g = rgb[1], b = rgb[2];
        for (int c = 0; c < 3; ++c)
            rgb[c] = static_cast<float>(matrix[c * 3] * r + matrix[c * 3 + 1] * g + matrix[c * 3 + 2] * b);
    }

}  // namespace

ColorSpace::ColorSpace(const std::string& name)
    : name_(name)
{
    const auto& data = definition(name);
    for (int i = 0; i < 8; ++i)
        chromaticities_[i] = static_cast<float>(data.xy[i]);
    luminanceWeights_ = data.luminance;
}

NativeGamut::NativeGamut(Type type)
{
    if (type != Type::AWG3 && type != Type::AWG4)
        throw std::invalid_argument("unsupported native ARRI gamut");
    const auto& data = definition(type == Type::AWG3 ? "AWG3" : "AWG4");
    // Only native ARRI definitions enter this conversion path. The normalized
    // Y row and published primaries retain the previous double-precision matrices.
    for (int c = 0; c < 3; ++c) {
        const double x = data.xy[2 * c], y = data.xy[2 * c + 1];
        rgbToXYZ_[c] = (x / y) * data.luminance[c];
        rgbToXYZ_[3 + c] = data.luminance[c];
        rgbToXYZ_[6 + c] = ((1 - x - y) / y) * data.luminance[c];
    }
    xyzToRGB_ = inverse(rgbToXYZ_);
}

void
NativeGamut::fromXYZ(float* xyzD65) const
{
    applyMatrix(xyzToRGB_, xyzD65);
}

void
NativeGamut::toXYZ(float* linearRGB) const
{
    applyMatrix(rgbToXYZ_, linearRGB);
}

double
ColorSpace::luminance(const float* rgb) const
{
    return luminanceWeights_[0] * rgb[0] + luminanceWeights_[1] * rgb[1] + luminanceWeights_[2] * rgb[2];
}

const std::vector<ChartEncoding>&
ColorTransform::encodings()
{
    static const std::vector<ChartEncoding> values = {
        { "LogC3", "ARRI LogC3 (EI800)", "Linear ARRI Wide Gamut 3", "AWG3", "LogC3", false },
        { "LogC4", "ARRI LogC4", "Linear ARRI Wide Gamut 4", "AWG4", "LogC4", false },
        { "AWG3Linear", "Linear ARRI Wide Gamut 3", "Linear ARRI Wide Gamut 3", "AWG3", "Linear", true },
        { "AWG4Linear", "Linear ARRI Wide Gamut 4", "Linear ARRI Wide Gamut 4", "AWG4", "Linear", true },
        { "CanonLog2", "CanonLog2 CinemaGamut D55", "Linear CinemaGamut D55", "Cinema Gamut D55", "Canon Log2", false },
        { "CanonLog3", "CanonLog3 CinemaGamut D55", "Linear CinemaGamut D55", "Cinema Gamut D55", "Canon Log3", false },
        { "SonySLog3", "S-Log3 S-Gamut3", "Linear S-Gamut3", "S-Gamut3", "S-Log3", false },
        { "SonySLog3Cine", "S-Log3 S-Gamut3.Cine", "Linear S-Gamut3.Cine", "S-Gamut3.Cine", "S-Log3", false },
        { "REDLog3G10", "Log3G10 REDWideGamutRGB", "Linear REDWideGamutRGB", "REDWideGamutRGB", "Log3G10", false },
        { "Rec709", "Camera Rec.709", "Linear Rec.709 (sRGB)", "Rec.709", "Rec.709", false },
        { "sRGB", "sRGB Encoded Rec.709 (sRGB)", "Linear Rec.709 (sRGB)", "Rec.709", "sRGB", false },
        { "ACEScg", "ACEScg", "ACEScg", "ACEScg", "Linear", true },
        { "ACES2065-1", "ACES2065-1", "ACES2065-1", "ACES2065-1", "Linear", true },
        { "Rec709Linear", "Linear Rec.709 (sRGB)", "Linear Rec.709 (sRGB)", "Rec.709", "Linear", true }
    };
    return values;
}

const ChartEncoding&
ColorTransform::find(const std::string& name)
{
    for (const auto& value : encodings())
        if (value.name == name)
            return value;
    throw std::invalid_argument("unknown chart encoding: " + name);
}

std::vector<std::string>
ColorTransform::names()
{
    std::vector<std::string> result;
    for (const auto& value : encodings())
        result.push_back(value.name);
    return result;
}

ColorTransform::ColorTransform(const std::string& name, const std::string& configFile, int ei)
    : encoding_(find(name))
    , outputSpace_(encoding_.gamut)
    , arriGamut_(encoding_.gamut == "AWG4" ? NativeGamut::Type::AWG4 : NativeGamut::Type::AWG3)
    , gamma_((name == "LogC3" || name == "AWG3Linear")   ? Gamma::Type::LogC3
             : (name == "LogC4" || name == "AWG4Linear") ? Gamma::Type::LogC4
                                                         : Gamma::Type::Linear,
             ei)
    , native_(name == "LogC3" || name == "LogC4" || name == "AWG3Linear" || name == "AWG4Linear")
{
    if (native_) {
        if (encoding_.gamut == "AWG4") {
            // Neutral/sample RGB enters as AWG3. Both ARRI gamuts use D65.
            const NativeGamut source;
            const auto& from = source.rgbToXYZMatrix();
            const auto& to = arriGamut_.xyzToRGBMatrix();
            for (int r = 0; r < 3; ++r)
                for (int c = 0; c < 3; ++c) {
                    nativeMatrix_[r * 3 + c] = 0;
                    for (int k = 0; k < 3; ++k)
                        nativeMatrix_[r * 3 + c] += to[r * 3 + k] * from[k * 3 + c];
                }
        }
        return;
    }
    auto config = OCIO::Config::CreateFromFile(configFile.c_str());
    config->validate();
    processor_ = config->getProcessor("Linear ARRI Wide Gamut 3", encoding_.ocioName.c_str())
                     ->getOptimizedCPUProcessor(OCIO::OPTIMIZATION_LOSSLESS);
    decoder_ = config->getProcessor(encoding_.ocioName.c_str(), encoding_.linearSpace.c_str())
                   ->getOptimizedCPUProcessor(OCIO::OPTIMIZATION_LOSSLESS);
}

void
ColorTransform::applyRGB(float* rgb) const
{
    if (native_) {
        if (encoding_.gamut == "AWG4")
            applyMatrix(nativeMatrix_, rgb);
        if (!encoding_.linear)
            for (int c = 0; c < 3; ++c)
                rgb[c] = static_cast<float>(gamma_.encode(rgb[c]));
    }
    else
        processor_->applyRGB(rgb);
    // Float data retains the transform's range. Quantization/clipping belongs to file storage.
}

void
ColorTransform::applyXYZ(float* xyzD65) const
{
    arriGamut_.fromXYZ(xyzD65);
    if (native_) {
        if (!encoding_.linear)
            for (int c = 0; c < 3; ++c)
                xyzD65[c] = static_cast<float>(gamma_.encode(xyzD65[c]));
    }
    else
        processor_->applyRGB(xyzD65);
}

double
ColorTransform::sceneLuminance(const float* outputRGB) const
{
    float rgb[3] = { outputRGB[0], outputRGB[1], outputRGB[2] };
    if (native_) {
        if (!encoding_.linear)
            for (float& c : rgb)
                c = static_cast<float>(gamma_.decode(c));
    }
    else
        decoder_->applyRGB(rgb);
    return outputSpace_.luminance(rgb);
}

}  // namespace logc
