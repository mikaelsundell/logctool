// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2022 - present Mikael Sundell.

#pragma once
#include "gamma.h"

#include <OpenColorIO/OpenColorIO.h>
#include <array>
#include <string>
#include <vector>

namespace logc {

// Output metadata and scene-linear luminance for diagnostics; no gamut conversion.
class ColorSpace {
public:
    explicit ColorSpace(const std::string& name = "AWG3");

    const std::string& name() const { return name_; }

    double luminance(const float* linearRGB) const;

    const std::array<float, 8>& chromaticities() const { return chromaticities_; }

private:
    std::string name_;
    std::array<float, 8> chromaticities_;
    std::array<double, 3> luminanceWeights_;
};

// Native D65 RGB / XYZ conversion is restricted to ARRI's two gamuts.
class NativeGamut {
public:
    enum class Type { AWG3, AWG4 };
    using Matrix = std::array<double, 9>;
    explicit NativeGamut(Type type = Type::AWG3);
    void fromXYZ(float* xyzD65) const;
    void toXYZ(float* linearRGB) const;

    const Matrix& rgbToXYZMatrix() const { return rgbToXYZ_; }

    const Matrix& xyzToRGBMatrix() const { return xyzToRGB_; }

private:
    Matrix rgbToXYZ_, xyzToRGB_;
};

// A supported complete gamut/encoding pair, never a curve applied to arbitrary primaries.
struct ChartEncoding {
    std::string name, ocioName, linearSpace, gamut, transfer;
    bool linear;
};

class ColorTransform {
public:
    // Neutral samples enter as linear AWG3; color patches enter as XYZ D65.
    // ARRI gamuts and curves are native; additional pairs use OCIO.
    ColorTransform(const std::string& name, const std::string& configFile, int ei = 800);
    void applyRGB(float* rgb) const;
    void applyXYZ(float* xyzD65) const;

    bool isNative() const { return native_; }

    double sceneLuminance(const float* outputRGB) const;

    bool isLinear() const { return encoding_.linear; }

    const ColorSpace& outputSpace() const { return outputSpace_; }

    const ChartEncoding& encoding() const { return encoding_; }

    static const std::vector<ChartEncoding>& encodings();
    static std::vector<std::string> names();
    static const ChartEncoding& find(const std::string& name);

private:
    ChartEncoding encoding_;
    ColorSpace outputSpace_;
    // Native destination for ARRI charts, otherwise the AWG3 source for OCIO.
    NativeGamut arriGamut_;
    NativeGamut::Matrix nativeMatrix_;
    Gamma gamma_;
    bool native_;
    OCIO_NAMESPACE::ConstCPUProcessorRcPtr processor_, decoder_;
};

}  // namespace logc
