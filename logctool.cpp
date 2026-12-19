// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2022 - present Mikael Sundell.

#include "colorspace.h"

#include <cmath>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <limits>
#include <memory>
#include <regex>
#include <variant>
#include <vector>

// imath
#include <Imath/ImathMatrix.h>
#include <Imath/ImathVec.h>

// openimageio
#include <OpenImageIO/argparse.h>
#include <OpenImageIO/filesystem.h>
#include <OpenImageIO/imagebuf.h>
#include <OpenImageIO/imagebufalgo.h>
#include <OpenImageIO/imageio.h>
#include <OpenImageIO/sysutil.h>
#include <OpenImageIO/typedesc.h>

using namespace OIIO;

// opencolorio
#include <OpenColorIO/OpenColorIO.h>
namespace OCIO = OCIO_NAMESPACE;
using namespace OCIO;

// boost
#include <boost/property_tree/json_parser.hpp>
#include <boost/property_tree/ptree.hpp>

using namespace boost::property_tree;

// prints
template<typename T>
static void
print_info(std::string param, const T& value = T())
{
    std::cout << "info: " << param << value << std::endl;
}

static void
print_info(std::string param)
{
    print_info<std::string>(param);
}

template<typename T>
static void
print_warning(std::string param, const T& value = T())
{
    std::cout << "warning: " << param << value << std::endl;
}

static void
print_warning(std::string param)
{
    print_warning<std::string>(param);
}

template<typename T>
static void
print_error(std::string param, const T& value = T())
{
    std::cerr << "error: " << param << value << std::endl;
}

static void
print_error(std::string param)
{
    print_error<std::string>(param);
}

// logc tool
struct LogCTool {
    bool help = false;
    bool verbose = false;
    bool transforms = false;
    int ei = 800;
    int width = 1024;
    int height = 512;
    int channels = 3;
    float midgray = 0.18;
    std::string dataformat = "float";
    std::string transform;
    std::string logc = "LogC3";
    std::string ocioconfig;
    std::string outputtype = "stepchart";
    std::string outputfilename;
    std::string outputfalsecolorcubefile;
    std::string outputstopscubefile;
    std::string outputcolorcubefile;
    bool outputlinear = false;
    bool outputnolabels = false;
    int code = EXIT_SUCCESS;
};

static LogCTool tool;

static void
print_help(ArgParse& ap)
{
    ap.print_help();
}

std::string
datetime()
{
    std::time_t now = time(NULL);
    struct tm tm;
    Sysutil::get_local_time(&now, &tm);
    char datetime[20];
    strftime(datetime, 20, "%Y-%m-%d %H:%M:%S", &tm);
    return std::string(datetime);
}

Imath::Vec3<float>
hsv_to_rgb(const Imath::Vec3<float>& hsv)
{
    float hue = hsv.x;
    float saturation = hsv.y;
    float value = hsv.z;
    hue = std::fmod(hue, 360.0f);
    if (hue < 0)
        hue += 360.0f;
    int hi = static_cast<int>(std::floor(hue / 60.0f)) % 6;
    float f = hue / 60.0f - static_cast<float>(hi);
    float p = value * (1.0f - saturation);
    float q = value * (1.0f - f * saturation);
    float t = value * (1.0f - (1.0f - f) * saturation);

    float r, g, b;
    switch (hi) {
    case 0:
        r = value;
        g = t;
        b = p;
        break;
    case 1:
        r = q;
        g = value;
        b = p;
        break;
    case 2:
        r = p;
        g = value;
        b = t;
        break;
    case 3:
        r = p;
        g = q;
        b = value;
        break;
    case 4:
        r = t;
        g = p;
        b = value;
        break;
    case 5:
        r = value;
        g = p;
        b = q;
        break;
    }

    return Imath::Vec3<float>(r, g, b);
}

float
srgb_to_linear(float value)
{
    return value <= .04045f ? value / 12.92f : std::pow((value + .055f) / 1.055f, 2.4f);
}

int
_10bit_to_int(int value)
{
    return (value >> 6);  // bit shift by 6 for 10 bit representation
}

std::string
float_to_str(float value, int precision = 2)
{
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(precision) << value;
    return oss.str();
}

std::string
percent_to_str(float value)
{
    std::ostringstream oss;
    oss << std::fixed << std::setprecision(1) << value * 100 << '%';
    return oss.str();
}

std::string
int_to_str(uint64_t value)
{
    return std::to_string(value);
}

std::string
_10bit_to_str(int value)
{
    return std::to_string(_10bit_to_int(value));  // 10bit stored 16bit and bitshifted for strings
}

std::string
program_path(const std::string& path)
{
    return Filesystem::parent_path(Sysutil::this_program_path()) + path;
}

std::string
font_path(const std::string& font)
{
    return Filesystem::parent_path(Sysutil::this_program_path()) + "/fonts/" + font;
}

std::string
resources_path(const std::string& resource)
{
    return Filesystem::parent_path(Sysutil::this_program_path()) + "/resources/" + resource;
}

Imath::Vec3<float>
mult_matrix(const Imath::Vec3<float>& src, const Imath::Matrix33<float>& matrix)
{
    return src * matrix.transposed();  // imath row-order from column-order convention
}

// Color space and conversions, with support for illuminants and white point adaptation.
// https://github.com/mikaelsundell/colortool
Imath::Vec3<float>
lab_to_d50(const Imath::Vec3<float>& src)
{
    const double Xn = 0.96422;
    const double Yn = 1.00000;
    const double Zn = 0.82521;
    double fy = (src.x + 16.0) / 116.0;
    double fx = fy + (src.y / 500.0);
    double fz = fy - (src.z / 200.0);
    double fx3 = std::pow(fx, 3.0);
    double fz3 = std::pow(fz, 3.0);
    float X = (fx3 > 0.008856) ? fx3 : ((fx - 16.0 / 116.0) / 7.787);
    float Y = (src.x > 8.0) ? std::pow(((src.x + 16.0) / 116.0), 3.0) : (src.x / 903.3);
    float Z = (fz3 > 0.008856) ? fz3 : ((fz - 16.0 / 116.0) / 7.787);
    X *= Xn;
    Y *= Yn;
    Z *= Zn;
    return Imath::Vec3<float>(X, Y, Z);
}

Imath::Vec3<float>
d50_to_d65(const Imath::Vec3<float>& src)
{
    // Bradford adaptation from the Lab D50 white (.96422, 1, .82521)
    // to the exact D65 xy white (.3127, .3290) used by AWG3.
    Imath::Matrix33<float> matrix(0.955536672049145f, -0.0230601727449711f, 0.0632184896855547f, -0.0283153746945894f,
                                  1.00995141221114f, 0.0210259671803239f, 0.0123087532118018f, -0.0205005991934192f,
                                  1.33019474307317f);
    return mult_matrix(src, matrix);
}

// Shared processor used by every chart, background, and diagnostic LUT path.
struct ImageTransform {
    std::shared_ptr<logc::ColorTransform> conversion;

    void applyRGB(float* rgb) const { conversion->applyRGB(rgb); }

    void applyXYZ(float* xyzD65) const { conversion->applyXYZ(xyzD65); }
};

using ImageTransformPtr = std::shared_ptr<ImageTransform>;

// patch
struct Patch {
    int no;
    std::string name;
    float cieLabd50_l;
    float cieLabd50_a;
    float cieLabd50_b;
    // optional
    float sRGB_r;
    float sRGB_g;
    float sRGB_b;
    float munsell_hue;
    float munsell_value;
    float munsell_chroma;
};

std::vector<Patch>
load_patches(const std::string& jsonfile)
{
    std::vector<Patch> patches;
    std::ifstream json(jsonfile);
    if (!json.is_open()) {
        print_error("could not open colorpatches file: ", jsonfile);
        return patches;
    }
    ptree pt;
    read_json(jsonfile, pt);
    for (const auto& item : pt) {
        const ptree& data = item.second;
        Patch patch;
        patch.name = data.get<std::string>("name", "");
        patch.cieLabd50_l = data.get<float>("CIE L*a*b*.L*", 0.0f);
        patch.cieLabd50_a = data.get<float>("CIE L*a*b*.a*", 0.0f);
        patch.cieLabd50_b = data.get<float>("CIE L*a*b*.b*", 0.0f);
        // optional
        patch.sRGB_r = data.get<float>("sRGB.R", 0.0f);
        patch.sRGB_g = data.get<float>("sRGB.G", 0.0f);
        patch.sRGB_b = data.get<float>("sRGB.B", 0.0f);
        std::string munsell_hue = data.get<std::string>("Munsell Notation.Hue", "");
        patch.munsell_hue = 0.0f;
        if (!munsell_hue.empty()) {
            size_t space_pos = munsell_hue.find(' ');
            if (space_pos != std::string::npos) {
                std::string hue_numeric = munsell_hue.substr(0, space_pos);
                try {
                    patch.munsell_hue = std::stof(hue_numeric);
                } catch (...) {
                    patch.munsell_hue = 0.0f;
                }
            }
        }
        patch.munsell_value = data.get<float>("Munsell Notation.Value", 0.0f);
        patch.munsell_chroma = data.get<float>("Munsell Notation.Chroma", 0.0f);
        patches.push_back(patch);
    }
    return patches;
}

void
render_patches(ImageBuf& imageBuf, const std::vector<Patch>& patches, int patchrows, int patchcols, int patchwidth,
               int patchheight, int spacing, float sizecode, float sizelabel, const TypeDesc& typedesc, bool is10bit,
               double typelimit, const ImageTransformPtr& transformProcessor, bool outputnolabels, bool row_order)
{
    const int width = imageBuf.spec().width;
    const int height = imageBuf.spec().height;
    const int channels = imageBuf.nchannels();

    const std::string fontfile = font_path("Roboto.ttf");

    for (int row = 0; row < patchrows; ++row) {
        for (int col = 0; col < patchcols; ++col) {
            const int no = row_order ? (row * patchcols + col) : (col * patchrows + row);

            const auto& patch = patches[no];

            Imath::Vec3<float> xyz = d50_to_d65(
                lab_to_d50(Imath::Vec3<float>(patch.cieLabd50_l, patch.cieLabd50_a, patch.cieLabd50_b)));

            Imath::Vec3<float> out = xyz;

            if (transformProcessor) {
                float rgb[3] = { out.x, out.y, out.z };
                transformProcessor->applyXYZ(rgb);
                out.setValue(rgb[0], rgb[1], rgb[2]);
            }

            const int x0 = col * (patchwidth + spacing) + spacing;
            const int y0 = row * (patchheight + spacing) + spacing;
            const int x1 = x0 + patchwidth;
            const int y1 = y0 + patchheight;

            ImageBufAlgo::fill(imageBuf, { out.x, out.y, out.z }, ROI(x0, x1, y0, y1, 0, 1, 0, std::min(3, channels)));

            if (!outputnolabels) {
                const float ink = patch.cieLabd50_l > 60 ? 0.0f : 1.0f;
                const float fontcolor[4] = { ink, ink, ink, 1 };
                std::string code;
                if (typedesc.is_floating_point()) {
                    code = float_to_str(out.x) + ", " + float_to_str(out.y) + ", " + float_to_str(out.z);
                }
                else {
                    auto q = [&](float f) -> uint32_t {
                        return static_cast<uint32_t>(std::llround(std::max(0.0, std::min(1.0, double(f))) * typelimit));
                    };
                    uint32_t xi = q(out.x), yi = q(out.y), zi = q(out.z);
                    if (is10bit) {
                        code = _10bit_to_str(xi) + ", " + _10bit_to_str(yi) + ", " + _10bit_to_str(zi);
                    }
                    else {
                        code = int_to_str(xi) + ", " + int_to_str(yi) + ", " + int_to_str(zi);
                    }
                }

                const int cx = x0 + patchwidth / 2;
                const int ty = y0;

                ImageBufAlgo::render_text(imageBuf, cx, ty + (int)std::round(patchheight * 0.50f), patch.name, sizecode,
                                          fontfile, fontcolor, ImageBufAlgo::TextAlignX::Center,
                                          ImageBufAlgo::TextAlignY::Center);

                ImageBufAlgo::render_text(imageBuf, cx, ty + (int)std::round(patchheight * 0.9f), code, sizelabel,
                                          fontfile, fontcolor, ImageBufAlgo::TextAlignX::Center,
                                          ImageBufAlgo::TextAlignY::Center);
            }
        }
    }
}

static void
render_reference_patches(OIIO::ImageBuf& imageBuf, const std::vector<Patch>& patches, int referencex,
                         int referenceheight, int spacing, float sizecode, float sizelabel,
                         const OIIO::TypeDesc& typedesc, bool is10bit, double typelimit,
                         const ImageTransformPtr& transformProcessor, bool outputnolabels, int white_index,
                         int black_index)
{
    const int width = imageBuf.spec().width;
    const int height = imageBuf.spec().height;
    const int nch = imageBuf.nchannels();

    const int indices[2] = { white_index, black_index };
    const std::string fontfile = font_path("Roboto.ttf");

    for (int i = 0; i < 2; ++i) {
        const auto& patch = patches[indices[i]];

        Imath::Vec3<float> xyz = d50_to_d65(
            lab_to_d50(Imath::Vec3<float>(patch.cieLabd50_l, patch.cieLabd50_a, patch.cieLabd50_b)));

        Imath::Vec3<float> out = xyz;

        if (transformProcessor) {
            float rgb[3] = { out.x, out.y, out.z };
            transformProcessor->applyXYZ(rgb);
            out.setValue(rgb[0], rgb[1], rgb[2]);
        }

        const int x0 = referencex;
        const int x1 = width - spacing;
        const int y0 = i * (referenceheight + spacing) + spacing;
        const int y1 = y0 + referenceheight - 1;

        ImageBufAlgo::fill(imageBuf, { out.x, out.y, out.z }, OIIO::ROI(x0, x1, y0, y1, 0, 1, 0, std::min(3, nch)));

        if (!outputnolabels) {
            const float ink = patch.cieLabd50_l > 60 ? 0.0f : 1.0f;
            const float fontcolor[4] = { ink, ink, ink, 1 };
            std::string code;
            if (typedesc.is_floating_point()) {
                code = float_to_str(out.x) + ", " + float_to_str(out.y) + ", " + float_to_str(out.z);
            }
            else {
                auto q = [&](float f) -> uint32_t {
                    return static_cast<uint32_t>(std::llround(std::max(0.0, std::min(1.0, double(f))) * typelimit));
                };
                uint32_t xi = q(out.x), yi = q(out.y), zi = q(out.z);
                if (is10bit) {
                    code = _10bit_to_str(xi) + ", " + _10bit_to_str(yi) + ", " + _10bit_to_str(zi);
                }
                else {
                    code = int_to_str(xi) + ", " + int_to_str(yi) + ", " + int_to_str(zi);
                }
            }

            const int cx = referencex + ((width - referencex - spacing) / 2);

            ImageBufAlgo::render_text(imageBuf, cx, y0 + (int)std::round(referenceheight * 0.48f), patch.name, sizecode,
                                      fontfile, fontcolor, ImageBufAlgo::TextAlignX::Center,
                                      ImageBufAlgo::TextAlignY::Center);

            ImageBufAlgo::render_text(imageBuf, cx, y0 + (int)std::round(referenceheight * 0.55f), code, sizelabel,
                                      fontfile, fontcolor, ImageBufAlgo::TextAlignX::Center,
                                      ImageBufAlgo::TextAlignY::Center);
        }
    }
}

void
render_labels(OIIO::ImageBuf& imageBuf, const std::string& dataformat, const std::string& outputfilename,
              const std::string& right_label, const std::string& transform)
{
    const int width = imageBuf.spec().width;
    const int height = imageBuf.spec().height;

    const float fontsmall = height * 0.025f;
    const float fontlabel = height * 0.018f;
    const float xpad = width * 0.02f;
    const float ybase = height - height * 0.04f;
    const float fontcolor[4] = { 1, 1, 1, 1 };
    const std::string fontfile = font_path("Roboto.ttf");

    std::string left = std::string("Logctool ") + datetime() + " " + Filesystem::filename(outputfilename) + " ("
                       + dataformat + " " + std::to_string(width) + "x" + std::to_string(height) + ")";

    OIIO::ImageBufAlgo::render_text(imageBuf, (int)std::round(xpad), (int)std::round(ybase - fontsmall * 1.15f),
                                    transform, fontlabel, fontfile, fontcolor, OIIO::ImageBufAlgo::TextAlignX::Left,
                                    OIIO::ImageBufAlgo::TextAlignY::Center);

    OIIO::ImageBufAlgo::render_text(imageBuf, (int)std::round(xpad), (int)std::round(ybase), left, fontsmall, fontfile,
                                    fontcolor, OIIO::ImageBufAlgo::TextAlignX::Left,
                                    OIIO::ImageBufAlgo::TextAlignY::Center);

    OIIO::ImageBufAlgo::render_text(imageBuf, (int)std::round(width - xpad), (int)std::round(ybase), right_label,
                                    fontsmall, fontfile, fontcolor, OIIO::ImageBufAlgo::TextAlignX::Right,
                                    OIIO::ImageBufAlgo::TextAlignY::Center);
}

// main
int
main(int argc, const char* argv[])
{
    // Helpful for debugging to make sure that any crashes dump a stack
    // trace.
    Sysutil::setup_crash_stacktrace("stdout");

    Filesystem::convert_native_arguments(argc, (const char**)argv);
    ArgParse ap;

    ap.intro("logctool -- a set of utilities for processing logc encoded images\n");
    ap.usage("logctool [options] filename...").add_help(false).exit_on_error(true);

    ap.separator("General flags:");
    ap.arg("--help", &tool.help).help("Print help message");

    ap.arg("-v", &tool.verbose).help("Verbose status messages");

    ap.arg("--transforms", &tool.transforms).help("List all transforms");

    ap.arg("--logc %s:VERSION", &tool.logc).help("Native chart: LogC3 (AWG3, default) or LogC4 (AWG4)");
    ap.arg("--ei %d:EI", &tool.ei).help("ARRI exposure index (LogC4 curve is EI independent)");

    ap.arg("--dataformat %s:DATAFORMAT", &tool.dataformat)
        .help("LogC format. Options: float (default), uint8, uint10, uint16, uint32");


    ap.arg("--transform %s:TRANSFORM", &tool.transform).help("Output pair (native ARRI or complete OCIO conversion)");

    ap.arg("--ocioconfig %s:FILE", &tool.ocioconfig)
        .help("OCIO config for additional camera/CG outputs (default: bundled ACES 2.0 studio config)");

    ap.separator("Output flags:");
    ap.arg("--outputtype %s:OUTTYPE", &tool.outputtype)
        .help("Output type. Options: stepchart (default), classic, digitalsg");

    ap.arg("--outputfilename %s:OUTFILENAME", &tool.outputfilename).help("Output filename of log steps");

    ap.arg("--outputwidth %d:WIDTH", &tool.width).help("Output width of log steps");

    ap.arg("--outputheight %d:HEIGHT", &tool.height).help("Output height of log steps");

    ap.arg("--outputlinear", &tool.outputlinear).help("Output scene-linear native ARRI gamut (float EXR)");

    ap.arg("--outputnolabels", &tool.outputnolabels).help("Output no labels");

    ap.arg("--outputfalsecolorcubefile %s:FILE", &tool.outputfalsecolorcubefile)
        .help("Optional output false color cube (lut) file");

    ap.arg("--outputstopscubefile %s:FILE", &tool.outputstopscubefile).help("Optional output stops cube (lut) file");

    ap.arg("--outputcolorcubefile %s:FILE", &tool.outputcolorcubefile).help("Optional output color cube (exr) file");

    // clang-format on
    if (ap.parse_args(argc, (const char**)argv) < 0) {
        print_error("Could no parse arguments: ", ap.geterror());
        print_help(ap);
        ap.abort();
        return EXIT_FAILURE;
    }
    if (ap["help"].get<int>()) {
        print_help(ap);
        ap.abort();
        return EXIT_SUCCESS;
    }

    if (!tool.transforms) {
        if (!tool.ei) {
            print_error("missing parameter: ", "ei");
            ap.briefusage();
            ap.abort();
            return EXIT_FAILURE;
        }
        if (!tool.dataformat.size()) {
            print_error("missing parameter: ", "dataformat");
            ap.briefusage();
            ap.abort();
            return EXIT_FAILURE;
        }
        if (!tool.outputtype.size()) {
            print_error("missing parameter: ", "outputtype");
            ap.briefusage();
            ap.abort();
            return EXIT_FAILURE;
        }
        if (!tool.outputfilename.size()) {
            print_error("missing parameter: ", "outputfilename");
            ap.briefusage();
            ap.abort();
            return EXIT_FAILURE;
        }
        if (argc <= 1) {
            ap.briefusage();
            print_error("For detailed help: logctool --help");
            return EXIT_FAILURE;
        }
    }

    // logc program
    print_info("logctool -- a set of utilities for processing logc encoded images");

    if (tool.ocioconfig.empty())
        tool.ocioconfig = resources_path("configs/studio-config-v4.0.0_aces-v2.0_ocio-v2.5.ocio");
    if (tool.transforms) {
        for (const auto& e : logc::ColorTransform::encodings())
            print_info(e.name + ": ", e.gamut + " / " + e.transfer + " [" + e.ocioName + "]");
        return EXIT_SUCCESS;
    }
    if (tool.logc != "LogC3" && tool.logc != "LogC4") {
        print_error("--logc must be LogC3 or LogC4");
        return EXIT_FAILURE;
    }
    if (tool.outputlinear && !tool.transform.empty()) {
        print_error("--outputlinear selects the native ARRI gamut; choose a linear --transform directly for CG");
        return EXIT_FAILURE;
    }
    if (tool.width < 17 || tool.height < 1) {
        print_error("output dimensions require width >= 17 and height >= 1");
        return EXIT_FAILURE;
    }
    if (tool.ei <= 0) {
        print_error("exposure index must be positive");
        return EXIT_FAILURE;
    }
    const std::string outputEncoding = !tool.transform.empty() ? tool.transform
                                       : tool.outputlinear     ? (tool.logc == "LogC4" ? "AWG4Linear" : "AWG3Linear")
                                                               : tool.logc;
    ImageTransformPtr transformProcessor = std::make_shared<ImageTransform>();
    try {
        transformProcessor->conversion = std::make_shared<logc::ColorTransform>(outputEncoding, tool.ocioconfig,
                                                                                tool.ei);
    } catch (const std::exception& error) {
        print_error(error.what());
        return EXIT_FAILURE;
    }
    const auto& encoding = transformProcessor->conversion->encoding();
    const bool nativeARRI = tool.transform.empty() || outputEncoding == "LogC3" || outputEncoding == "LogC4"
                            || outputEncoding == "AWG3Linear" || outputEncoding == "AWG4Linear";
    const bool linearCG = encoding.linear;
    if (linearCG && (tool.dataformat != "float" || Filesystem::extension(tool.outputfilename) != ".exr")) {
        print_error("scene-linear charts require --dataformat float and an .exr output");
        return EXIT_FAILURE;
    }
    const std::string chartLabel = encoding.gamut + " / " + encoding.transfer
                                   + (nativeARRI ? " EI:" + int_to_str(tool.ei) : "");
    print_info("chart: ", chartLabel);
    float midgray = 0.18f;
    float midlog = 0;
    // Patch and neutral generation is always scene-linear AWG3. One shared
    // processor converts native RGB or XYZ samples into the selected output.

    // image format
    TypeDesc typedesc = TypeDesc::UNKNOWN;
    bool is10bit = false;

    if (tool.dataformat == "float") {
        typedesc = TypeDesc::FLOAT;
    }
    else if (tool.dataformat == "uint8") {
        typedesc = TypeDesc::UINT8;
    }
    else if (tool.dataformat == "uint10") {
        typedesc = TypeDesc::UINT16;
        is10bit = true;  // 10bit stored 16bit and bitshifted in formats like DPX
    }
    else if (tool.dataformat == "uint16") {
        typedesc = TypeDesc::UINT16;
    }
    else if (tool.dataformat == "uint32") {
        typedesc = TypeDesc::UINT32;
    }
    else {
        print_error("unknown data format: ", tool.dataformat);
        ap.abort();
        return EXIT_FAILURE;
    }

    auto setColorMetadata = [&](ImageSpec& spec) {
        const bool srgbDPX = Filesystem::extension(tool.outputfilename) == ".dpx" && outputEncoding == "sRGB";
        if (Filesystem::extension(tool.outputfilename) == ".dpx") {
            spec.attribute("dpx:Colorimetric", "User defined");
            spec.attribute("dpx:Transfer", linearCG                     ? "Linear"
                                           : outputEncoding == "Rec709" ? "ITU-R 709-4"
                                           : outputEncoding == "sRGB"   ? "User defined"
                                                                        : "Logarithmic");
            if (srgbDPX)
                spec.attribute("ImageDescription", chartLabel);
        }
        const auto& c = transformProcessor->conversion->outputSpace().chromaticities();
        spec.attribute("chromaticities", TypeDesc(TypeDesc::FLOAT, TypeDesc::SCALAR, TypeDesc::NOXFORM, 8), c.data());
        spec.attribute("logctool:ColorSpace", encoding.gamut);
        spec.attribute("logctool:TransferFunction", encoding.transfer);
        spec.attribute("logctool:ChartEncoding", outputEncoding);
        spec.attribute("logctool:Description", chartLabel);
        spec.attribute("logctool:TransformBackend", transformProcessor->conversion->isNative() ? "native" : "ocio");
        if (nativeARRI)
            spec.attribute("logctool:ExposureIndex", tool.ei);
        // The config has a named LogC3 space only for EI800.
        // OIIO's DPX writer maps an sRGB oiio:ColorSpace to its BT.709 enum,
        // overriding dpx:Transfer. Let the explicit user-defined tag describe
        // sRGB DPX and retain its full encoding in ImageDescription instead.
        if (!srgbDPX && (outputEncoding != "LogC3" || tool.ei == 800))
            spec.attribute("oiio:ColorSpace", outputEncoding == "sRGB" ? "sRGB" : encoding.ocioName);
    };
    print_info("filename: ", tool.outputfilename);
    print_info("format: ", typedesc);
    if (is10bit) {
        print_info(" 10bit: ", "yes");
    }

    // transform
    if (!tool.transform.empty()) {
        print_info("transform: ", tool.transform);
    }

    // image data
    int width = tool.width;
    int height = tool.height;
    int channels = tool.channels;

    if (tool.verbose) {
        print_info(" width: ", width);
        print_info(" height: ", height);
        print_info(" channels: ", channels);
    }

    size_t typesize = typedesc.size();
    const double typelimit = std::pow(2.0, typesize * 8) - 1;
    size_t type10bitlimit = pow(2, 10) - 1;

    if (tool.verbose) {
        print_info(" typesize: ", typesize);
        print_info(" typelimit: ", typelimit);
        print_info(" type10bitlimit: ", type10bitlimit);
    }

    if (tool.outputtype == "stepchart") {
        print_info("image: stepchart");

        const int signalsize = 17;
        auto neutralSignal = [&](float linear) {
            const float value = linear;
            std::array<float, 3> rgb = { { value, value, value } };
            if (transformProcessor)
                transformProcessor->applyRGB(rgb.data());
            return rgb;
        };
        std::vector<std::array<float, 3>> signals;
        for (int stop = -8; stop <= 8; ++stop)
            signals.push_back(neutralSignal(std::ldexp(midgray, stop)));
        midlog = signals[8][0];
        print_info("signal stops: ", signalsize);
        // Process in float; OIIO performs saturating unsigned conversion when writing.
        {
            ImageSpec spec(width, height, channels, TypeDesc::FLOAT);
            setColorMetadata(spec);
            if (is10bit)
                spec.attribute("oiio:BitsPerSample", 10);
            ImageBuf imageBuf(spec);
            const auto background = neutralSignal(0);
            ImageBufAlgo::fill(imageBuf, { background[0], background[1], background[2] });
            const int stopwidth = width / signalsize;
            std::map<int, std::pair<int, double>> stops;
            for (int stop = 0; stop < signalsize; ++stop) {
                const double value = typedesc.is_floating_point()
                                         ? signals[stop][0]
                                         : std::llround(std::max(0.0, std::min(1.0, double(signals[stop][0])))
                                                        * typelimit);
                stops[stop - 8] = { stop * stopwidth + stopwidth / 2, value };
            }
            for (int y = 0; y < height; ++y) {
                for (int x = 0; x < width; ++x) {
                    const auto rgb = float(y) / height > .5f
                                         ? neutralSignal(std::pow(2.0f, float(x) / width * (signalsize - 1) - 8)
                                                         * midgray)
                                         : signals[std::min(signalsize - 1, x / stopwidth)];
                    imageBuf.setpixel(x, y, rgb.data());
                }
            }

            // labels
            {
                if (!tool.outputnolabels) {
                    float fillwidth = width * 0.4;
                    float fillheight = height * 0.2;
                    float fillcolor[3] = { midlog, midlog, midlog };

                    std::string font = "Roboto.ttf";
                    float fontsmall = height * 0.025;
                    float fontmedium = height * 0.04;
                    float fontlarge = height * 0.08;
                    float fontcolor[] = { 1, 1, 1, 1 };

                    float xbegin = (width - fillwidth) / 2.0;
                    float ybegin = (height - fillheight) / 2.0;

                    ImageBufAlgo::fill(imageBuf, fillcolor, ROI(xbegin, width - xbegin, ybegin, height - ybegin));

                    for (const auto& stop : stops) {
                        int x = stop.second.first;
                        double value = stop.second.second;
                        const float ink = stop.first > 0 ? 0.0f : 1.0f;
                        const float stopFont[4] = { ink, ink, ink, 1 };
                        ImageBufAlgo::render_text(imageBuf, x, height * 0.04, std::to_string(stop.first), fontmedium,
                                                  font_path(font), stopFont, ImageBufAlgo::TextAlignX::Center,
                                                  ImageBufAlgo::TextAlignY::Center);
                        // code and signal
                        {
                            std::string code, signal;
                            if (typedesc.is_floating_point()) {
                                code = float_to_str(value, 4);
                                signal = percent_to_str(value);
                            }
                            else {
                                if (is10bit) {
                                    code = _10bit_to_str(value);
                                    signal = percent_to_str((float)_10bit_to_int(value) / type10bitlimit);
                                }
                                else {
                                    code = int_to_str(value);
                                    signal = percent_to_str(value / typelimit);
                                }
                            }
                            ImageBufAlgo::render_text(imageBuf, x, height * 0.04 + fontmedium, code, fontsmall,
                                                      font_path(font), stopFont, ImageBufAlgo::TextAlignX::Center,
                                                      ImageBufAlgo::TextAlignY::Center);
                            ImageBufAlgo::render_text(imageBuf, x, height * 0.04 + fontmedium * 2, signal, fontsmall,
                                                      font_path(font), stopFont, ImageBufAlgo::TextAlignX::Center,
                                                      ImageBufAlgo::TextAlignY::Center);
                        }
                    }

                    const std::string title = encoding.transfer + " Ø:" + float_to_str(midgray)
                                              + (nativeARRI ? " EI:" + int_to_str(tool.ei) : "");
                    const std::string subtitle = encoding.gamut + " | Midgray: " + float_to_str(midlog, 4);
                    // Preserve the original compact panel and large title. Fit long gamut
                    // names inside the panel rather than widening it across the chart.
                    auto fittedFont = [&](const std::string& text, int preferred) {
                        const int available = int(fillwidth - height * .04f);
                        while (preferred > 1
                               && ImageBufAlgo::text_size(text, preferred, font_path(font)).width() > available)
                            --preferred;
                        return preferred;
                    };
                    const int titleFont = fittedFont(title, int(fontlarge));
                    const int subtitleFont = fittedFont(subtitle, int(fontmedium * .8f));
                    const int titleHeight = ImageBufAlgo::text_size(title, titleFont, font_path(font)).height();
                    const int subtitleHeight = ImageBufAlgo::text_size(subtitle, subtitleFont, font_path(font)).height();
                    const float textGap = height * .018f;
                    const float titleY = height * .5f - (subtitleHeight + textGap) * .5f;
                    const float subtitleY = height * .5f + (titleHeight + textGap) * .5f;
                    ImageBufAlgo::render_text(imageBuf, width / 2.0, titleY, title, titleFont, font_path(font),
                                              fontcolor, ImageBufAlgo::TextAlignX::Center,
                                              ImageBufAlgo::TextAlignY::Center);
                    ImageBufAlgo::render_text(imageBuf, width / 2.0, subtitleY, subtitle, subtitleFont, font_path(font),
                                              fontcolor, ImageBufAlgo::TextAlignX::Center,
                                              ImageBufAlgo::TextAlignY::Center);

                    // Keep footer text readable even where HDR steps clip in a display preview.
                    ImageBufAlgo::fill(imageBuf, { background[0], background[1], background[2] },
                                       ROI(0, width, int(height * .92f), height));
                    std::string logctool = "Logctool " + datetime() + " " + Filesystem::filename(tool.outputfilename)
                                           + " (" + tool.dataformat + " " + std::to_string(spec.width) + "x"
                                           + std::to_string(spec.height) + ")";

                    ImageBufAlgo::render_text(imageBuf, width * 0.02, height - height * 0.04, logctool, fontsmall,
                                              font_path(font), fontcolor, ImageBufAlgo::TextAlignX::Left,
                                              ImageBufAlgo::TextAlignY::Center);

                    ImageBufAlgo::render_text(imageBuf, width - (width * 0.02), height - height * 0.04, "stepchart",
                                              fontsmall, font_path(font), fontcolor, ImageBufAlgo::TextAlignX::Right,
                                              ImageBufAlgo::TextAlignY::Center);
                }
            }
            print_info("writing output file: ", tool.outputfilename);

            if (!imageBuf.write(tool.outputfilename, typedesc)) {
                print_error("could not write file: ", imageBuf.geterror());
                return EXIT_FAILURE;
            }
        }
    }
    else if (tool.outputtype == "classic") {
        print_info("type: classic");

        // patches
        std::vector<Patch> patches = load_patches(resources_path("classic.json"));
        if (patches.size() != 24) {
            print_error("could not match colorpatches 4 rows x 6 colums = 24, is now: ", patches.size());
            ap.abort();
            return EXIT_FAILURE;
        }

        // output image
        {
            // image buf
            ImageSpec spec(width, height, channels, TypeDesc::FLOAT);
            setColorMetadata(spec);
            if (is10bit) {
                spec.attribute("oiio:BitsPerSample", 10);
            }
            ImageBuf imageBuf(spec);

            // background
            {
                float rgb[3] = { 0, 0, 0 };
                transformProcessor->applyRGB(rgb);
                ImageBufAlgo::fill(imageBuf, { rgb[0], rgb[1], rgb[2] });
            }

            // render
            float spacing = width * 0.02;
            int colorswidth = width * 0.8;
            int patchrows = 4;
            int patchcols = 6;
            int patchwidth = (colorswidth - (patchcols + 1) * spacing) / patchcols;
            int patchheight = ((height - height * 0.05) - (patchrows + 1) * spacing) / patchrows;

            int imageheight = imageBuf.spec().height;
            float sizecode = imageheight * 0.015f;
            float sizelabel = imageheight * 0.025f;

            render_patches(imageBuf, patches, patchrows, patchcols, patchwidth, patchheight, spacing, sizecode,
                           sizelabel, typedesc, is10bit, typelimit, transformProcessor, tool.outputnolabels, true);

            int referencex = colorswidth;
            int referenceheight = ((height - height * 0.05f) - (2 + 1) * spacing) / 2;

            render_reference_patches(imageBuf, patches, referencex, referenceheight, spacing, sizecode, sizelabel,
                                     typedesc, is10bit, typelimit, transformProcessor, tool.outputnolabels, 18, 23);

            if (!tool.outputnolabels) {
                render_labels(imageBuf, tool.dataformat, tool.outputfilename, "Classic", chartLabel);
            }

            print_info("writing output file: ", tool.outputfilename);

            if (!imageBuf.write(tool.outputfilename, typedesc)) {
                print_error("could not write file: ", imageBuf.geterror());
                return EXIT_FAILURE;
            }
        }
    }
    else if (tool.outputtype == "digitalsg") {
        print_info("type: digitalsg");

        // patches
        std::vector<Patch> patches = load_patches(resources_path("digitalsg.json"));
        if (patches.size() != 140) {
            print_error("could not match colorpatches 10 rows x 14 colums = 140, is now: ", patches.size());
            ap.abort();
            return EXIT_FAILURE;
        }

        // output image
        {
            // image algo
            ImageSpec spec(width, height, channels, TypeDesc::FLOAT);
            setColorMetadata(spec);
            if (is10bit) {
                spec.attribute("oiio:BitsPerSample", 10);
            }
            ImageBuf imageBuf(spec);

            // background
            {
                float rgb[3] = { 0, 0, 0 };
                transformProcessor->applyRGB(rgb);
                ImageBufAlgo::fill(imageBuf, { rgb[0], rgb[1], rgb[2] });
            }

            // render
            float spacing = width * 0.02;
            int colorswidth = width * 0.8;
            int patchrows = 10;
            int patchcols = 14;
            int patchwidth = (colorswidth - (patchcols + 1) * spacing) / patchcols;
            int patchheight = ((height - height * 0.05) - (patchrows + 1) * spacing) / patchrows;

            int imageheight = imageBuf.spec().height;
            float sizecode = imageheight * 0.015f;
            float sizelabel = imageheight * 0.008f;

            render_patches(imageBuf, patches, patchrows, patchcols, patchwidth, patchheight, spacing, sizecode,
                           sizelabel, typedesc, is10bit, typelimit, transformProcessor, tool.outputnolabels, false);

            int referencex = colorswidth;
            int referenceheight = ((height - height * 0.05f) - (2 + 1) * spacing) / 2;

            render_reference_patches(imageBuf, patches, referencex, referenceheight, spacing, sizecode, sizelabel,
                                     typedesc, is10bit, typelimit, transformProcessor, tool.outputnolabels, 0, 20);

            if (!tool.outputnolabels) {
                render_labels(imageBuf, tool.dataformat, tool.outputfilename, "Digital SG", chartLabel);
            }

            print_info("writing output file: ", tool.outputfilename);

            if (!imageBuf.write(tool.outputfilename, typedesc)) {
                print_error("could not write file: ", imageBuf.geterror());
                return EXIT_FAILURE;
            }
        }
    }
    else {
        print_error("unknown output type: ", tool.outputtype);
        ap.abort();
        return EXIT_FAILURE;
    }

    auto sceneLuminance = [&](float r, float g, float b) {
        float rgb[3] = { r, g, b };
        return transformProcessor->conversion->sceneLuminance(rgb);
    };

    // output stops cube (LUT) file
    if (tool.outputfalsecolorcubefile.length()) {
        print_info("writing output false color cube (lut) file: ", tool.outputfalsecolorcubefile);

        int size = 32 + 1;
        int nsize = size * size * size;
        std::vector<float> values;

        // table
        std::vector<Imath::Vec4<float>> colors {
            // purple - black clipping
            Imath::Vec4<float>(-6, 250.0f, 0.6f, 0.6f),
            // blue
            Imath::Vec4<float>(-4, 200, 0.6f, 0.6f),
            // gray
            Imath::Vec4<float>(0, 90.0, 0.1f, 0.5f),
            // pink
            Imath::Vec4<float>(1, 330.0f, 0.8f, 0.9f),
            // yellow
            Imath::Vec4<float>(2.5, 50, 0.8f, 0.9f),
            // red - white clipping
            Imath::Vec4<float>(6, 5.0f, 0.6f, 1.0f),
        };

        for (Imath::Vec4<float>& color : colors) {
            color[0] = std::pow(2.0f, color[0] + .5f) * midgray;
        }

        for (unsigned i = 0; i < nsize; ++i) {
            float r = std::max(0.0f, std::min(1.0f, static_cast<float>(i % size) / (size - 1)));
            float g = std::max(0.0f, std::min(1.0f, static_cast<float>((i / size) % size) / (size - 1)));
            float b = std::max(0.0f, std::min(1.0f, static_cast<float>((i / (size * size)) % size) / (size - 1)));
            double y = sceneLuminance(r, g, b);

            int index = 0;
            for (Imath::Vec4<float>& color : colors) {
                if (y <= color[0] || index == colors.size() - 1) {
                    Imath::Vec3<float> rgb = hsv_to_rgb(Imath::Vec3<float>(color[1], color[2], color[3]));
                    values.push_back(srgb_to_linear(rgb[0]));
                    values.push_back(srgb_to_linear(rgb[1]));
                    values.push_back(srgb_to_linear(rgb[2]));
                    break;
                }
                index++;
            }
        }

        std::ofstream outputFile(tool.outputfalsecolorcubefile);
        if (outputFile) {
            outputFile << "# LogCTool False color LUT" << std::endl;
            outputFile << "#   Chart: " << chartLabel << std::endl;
            outputFile << "#   Input: " << chartLabel << std::endl;
            outputFile << "#   Exposure bands: decoded scene-linear luminance" << std::endl;
            if (tool.transform.size()) {
                outputFile << "#        : Transform: " << tool.transform << std::endl;
            }
            outputFile << "#        : floating point data (range 0.0 - 1.0)" << std::endl;
            outputFile << "#  Output: False color luminance colors" << std::endl;
            outputFile << "#        : linear Rec.709 RGB (range 0.0 - 1.0)" << std::endl;
            outputFile << std::endl;
            outputFile << "LUT_3D_SIZE " << size << std::endl;
            outputFile << "DOMAIN_MIN 0.0 0.0 0.0" << std::endl;
            outputFile << "DOMAIN_MAX 1.0 1.0 1.0" << std::endl;
            outputFile << std::endl;

            for (unsigned i = 0; i < nsize; ++i) {
                outputFile << values[i * 3] << " " << values[i * 3 + 1] << " " << values[i * 3 + 2] << std::endl;
            }
            outputFile.close();
        }
        else {
            print_error("could not open output false color cube (lut) file: ", tool.outputfalsecolorcubefile);
            return EXIT_FAILURE;
        }
    }

    // output stops cube (LUT) file
    if (tool.outputstopscubefile.length()) {
        print_info("writing output stops cube (lut) file: ", tool.outputstopscubefile);

        int size = 32 + 1;
        int nsize = size * size * size;
        std::vector<float> values;

        // table
        std::vector<Imath::Vec4<float>> colors {
            // blacks
            Imath::Vec4<float>(-8, 90.0f, 0.0f, 0.0f),
            Imath::Vec4<float>(-7, 90.0f, 0.0f, 0.0f),
            // purple - toe
            Imath::Vec4<float>(-6, 270.0f, 0.6f, 0.6f),
            Imath::Vec4<float>(-5, 270.0f, 0.4f, 0.8f),
            // cyan
            Imath::Vec4<float>(-4, 180.0f, 0.6f, 0.6f),
            Imath::Vec4<float>(-3, 180.0f, 0.4f, 0.8f),
            // green
            Imath::Vec4<float>(-2, 90.0f, 0.6f, 0.6f),
            Imath::Vec4<float>(-1, 90.0f, 0.4f, 0.8f),
            // gray
            Imath::Vec4<float>(0, 90.0, 0.1f, 0.5f),
            // yellow
            Imath::Vec4<float>(1, 60.0f, 0.8f, 0.9f),
            Imath::Vec4<float>(2, 60.0f, 0.6f, 1.0f),
            // orange
            Imath::Vec4<float>(3, 40.0f, 0.8f, 0.9f),
            Imath::Vec4<float>(4, 40.0f, 0.6f, 1.0f),
            // cerise
            Imath::Vec4<float>(5, 330.0f, 0.8f, 0.9f),
            Imath::Vec4<float>(6, 330.0f, 0.6f, 1.0f),
            // pink
            Imath::Vec4<float>(7, 90.0f, 0.0f, 0.9f),
            Imath::Vec4<float>(8, 90.0f, 0.0f, 1.0f),
        };

        for (Imath::Vec4<float>& color : colors) {
            color[0] = std::pow(2.0f, color[0] + .5f) * midgray;
        }

        for (unsigned i = 0; i < nsize; ++i) {
            float r = std::max(0.0f, std::min(1.0f, static_cast<float>(i % size) / (size - 1)));
            float g = std::max(0.0f, std::min(1.0f, static_cast<float>((i / size) % size) / (size - 1)));
            float b = std::max(0.0f, std::min(1.0f, static_cast<float>((i / (size * size)) % size) / (size - 1)));
            double y = sceneLuminance(r, g, b);

            int index = 0;
            for (Imath::Vec4<float>& color : colors) {
                if (y <= color[0] || index == colors.size() - 1) {
                    Imath::Vec3<float> rgb = hsv_to_rgb(Imath::Vec3<float>(color[1], color[2], color[3]));
                    values.push_back(srgb_to_linear(rgb[0]));
                    values.push_back(srgb_to_linear(rgb[1]));
                    values.push_back(srgb_to_linear(rgb[2]));
                    break;
                }
                index++;
            }
        }

        std::ofstream outputFile(tool.outputstopscubefile);
        if (outputFile) {
            outputFile << "# LogCTool Stops LUT" << std::endl;
            outputFile << "#   Chart: " << chartLabel << std::endl;
            outputFile << "#   Input: " << chartLabel << std::endl;
            outputFile << "#   Exposure bands: decoded scene-linear luminance" << std::endl;
            if (tool.transform.size()) {
                outputFile << "#        : Transform: " << tool.transform << std::endl;
            }
            outputFile << "#        : floating point data (range 0.0 - 1.0)" << std::endl;
            outputFile << "#  Output: Stops luminance colors" << std::endl;
            outputFile << "#        : linear Rec.709 RGB (range 0.0 - 1.0)" << std::endl;
            outputFile << std::endl;
            outputFile << "LUT_3D_SIZE " << size << std::endl;
            outputFile << "DOMAIN_MIN 0.0 0.0 0.0" << std::endl;
            outputFile << "DOMAIN_MAX 1.0 1.0 1.0" << std::endl;
            outputFile << std::endl;

            for (unsigned i = 0; i < nsize; ++i) {
                outputFile << values[i * 3] << " " << values[i * 3 + 1] << " " << values[i * 3 + 2] << std::endl;
            }
            outputFile.close();
        }
        else {
            print_error("could not open output stops cube (lut) file: ", tool.outputstopscubefile);
            return EXIT_FAILURE;
        }
    }

    // output color cube (exr) file
    if (tool.outputcolorcubefile.length()) {
        print_info("writing output color cube (exr) file: ", tool.outputcolorcubefile);

        int cubeSize = 33;
        int channels = 3;
        int width = cubeSize * cubeSize;
        int height = cubeSize;

        ImageSpec spec(width, height, channels, TypeDesc::FLOAT);
        spec.channelnames = { "R", "G", "B" };
        ImageBuf imageBuf(spec);
        for (int b = 0; b < cubeSize; ++b) {
            const float bv = float(b) / float(cubeSize - 1);

            const int offsetX = b * cubeSize;

            for (int y = 0; y < cubeSize; ++y) {
                const float gv = 1.0f - float(y) / float(cubeSize - 1);

                for (int x = 0; x < cubeSize; ++x) {
                    const float rv = float(x) / float(cubeSize - 1);

                    const int px = offsetX + x;
                    const int py = y;

                    float rgb[3] = { rv, gv, bv };
                    imageBuf.setpixel(px, py, rgb);
                }
            }
        }
        if (!imageBuf.write(tool.outputcolorcubefile)) {
            print_error("could not write output color cube (exr) file: ", imageBuf.geterror());
            return 1;
        }
    }
    return 0;
}
