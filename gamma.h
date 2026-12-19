// SPDX-License-Identifier: BSD-3-Clause
// Copyright (c) 2022 - present Mikael Sundell.

#pragma once
#include <string>

namespace logc {

// Transfer functions operate on scene-linear exposure, independently of RGB primaries.
class Gamma {
public:
    enum class Type { Linear, LogC3, LogC4 };

    struct LogCParameters {
        int ei;
        double cut, a, b, c, d, e, f;
    };

    explicit Gamma(Type type = Type::Linear, int ei = 800);
    double encode(double linear) const;
    double decode(double encoded) const;

    Type type() const { return type_; }

    const LogCParameters& parameters() const { return parameters_; }

private:
    Type type_;
    LogCParameters parameters_;
};

}  // namespace logc
