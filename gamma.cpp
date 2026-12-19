// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2022 - present Mikael Sundell.

#include "gamma.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace logc {
namespace {

    // ARRI LogC4 Specification, section 4.1 (relative scene exposure).
    const double a4 = (std::pow(2.0, 18) - 16) / 117.45;
    const double b4 = (1023.0 - 95) / 1023;
    const double c4 = 95.0 / 1023;
    const double s4 = 7 * std::log(2.0) * std::pow(2.0, 7 - 14 * c4 / b4) / (a4 * b4);
    const double t4 = (std::pow(2.0, 6 - 14 * c4 / b4) - 64) / a4;


    const Gamma::LogCParameters logcParameters[]
        = { { 160, .005561, 5.555556, .080216, .269036, .381991, 5.842037, .092778 },
            { 200, .006208, 5.555556, .076621, .266007, .382478, 5.776265, .092782 },
            { 250, .006871, 5.555556, .072941, .262978, .382966, 5.710494, .092786 },
            { 320, .007622, 5.555556, .068768, .259627, .383508, 5.637732, .092791 },
            { 400, .008318, 5.555556, .064901, .256598, .383999, 5.571960, .092795 },
            { 500, .009031, 5.555556, .060939, .253569, .384493, 5.506188, .092800 },
            { 640, .009840, 5.555556, .056443, .250219, .385040, 5.433426, .092805 },
            { 800, .010591, 5.555556, .052272, .247190, .385537, 5.367655, .092809 },
            { 1000, .011361, 5.555556, .047996, .244161, .386036, 5.301883, .092814 },
            { 1280, .012235, 5.555556, .043137, .240810, .386590, 5.229121, .092819 },
            { 1600, .013047, 5.555556, .038625, .237781, .387093, 5.163350, .092824 } };

}  // namespace

Gamma::Gamma(Type type, int ei)
    : type_(type)
    , parameters_ {}
{
    if (type == Type::Linear)
        return;
    if (type == Type::LogC4) {
        // LogC4 encoding is EI independent; retain a validated camera EI for identification.
        for (int supported : { 160, 200, 250, 320, 400, 500, 640, 800, 1000, 1280, 1600, 2000, 2560, 3200, 4800, 6400 })
            if (ei == supported) {
                parameters_.ei = ei;
                return;
            }
        throw std::invalid_argument("unsupported LogC4 exposure index: " + std::to_string(ei));
    }
    for (const auto& p : logcParameters)
        if (p.ei == ei) {
            parameters_ = p;
            return;
        }
    throw std::invalid_argument("unsupported LogC3 exposure index: " + std::to_string(ei));
}

double
Gamma::encode(double x) const
{
    const auto& p = parameters_;
    switch (type_) {
    case Type::Linear: return x;
    case Type::LogC3: return x > p.cut ? p.c * std::log10(p.a * x + p.b) + p.d : p.e * x + p.f;
    case Type::LogC4: return x < t4 ? (x - t4) / s4 : (std::log2(a4 * x + 64) - 6) * b4 / 14 + c4;
    }
    throw std::logic_error("unhandled transfer function");
}

double
Gamma::decode(double x) const
{
    const auto& p = parameters_;
    switch (type_) {
    case Type::Linear: return x;
    case Type::LogC3: return x > p.e * p.cut + p.f ? (std::pow(10, (x - p.d) / p.c) - p.b) / p.a : (x - p.f) / p.e;
    case Type::LogC4: return x < 0 ? x * s4 + t4 : (std::pow(2.0, 14 * (x - c4) / b4 + 6) - 64) / a4;
    }
    throw std::logic_error("unhandled transfer function");
}

}  // namespace logc
