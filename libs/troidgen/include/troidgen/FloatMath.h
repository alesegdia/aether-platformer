#pragma once

#include <cmath>
#include <cstdint>

// Float operations with the exact semantics the original relies on (rounding direction, NaN,
// signed zeros, saturation), so results match it bit for bit. All other float arithmetic in the
// port is plain IEEE single precision; the library is built without FMA contraction or fast-math
// (see CMakeLists.txt).

namespace troidgen::fmath {

/// Nearest int, ties toward positive infinity; NaN -> 0; saturates.
inline int32_t Round(float x)
{
    if (std::isnan(x))
    {
        return 0;
    }
    // x + 0.5 is exact in double (a float has 24 significant bits), so this is floor(x + 1/2).
    const double rounded = std::floor(static_cast<double>(x) + 0.5);
    if (rounded >= 2147483647.0)
    {
        return INT32_MAX;
    }
    if (rounded <= -2147483648.0)
    {
        return INT32_MIN;
    }
    return static_cast<int32_t>(rounded);
}

/// Truncates toward zero; NaN -> 0; saturates.
inline int32_t FloatToInt(float x)
{
    if (std::isnan(x))
    {
        return 0;
    }
    if (x >= 2147483648.0f)
    {
        return INT32_MAX;
    }
    if (x <= -2147483648.0f)
    {
        return INT32_MIN;
    }
    return static_cast<int32_t>(x);
}

/// -1, 1, or the argument itself for zeros and NaN.
inline float Signum(float x)
{
    if (x > 0.f)
    {
        return 1.f;
    }
    if (x < 0.f)
    {
        return -1.f;
    }
    return x;
}

/// The larger value; NaN if a is NaN; +0 over -0.
inline float Max(float a, float b)
{
    if (std::isnan(a))
    {
        return a;
    }
    if (a == 0.f && b == 0.f && std::signbit(a) && !std::signbit(b))
    {
        return b;
    }
    return a >= b ? a : b;
}

/// Square root in double precision, rounded to float.
inline float SqrtToFloat(double x)
{
    return static_cast<float>(std::sqrt(x));
}

}
