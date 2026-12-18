#include "troidgen/Random.h"

#include <cstdint>
#include <stdexcept>

namespace troidgen {

Random::Random(int64_t seed)
{
    SetSeed(seed);
}

void Random::SetSeed(int64_t seed)
{
    // The engine keeps the value modulo 2^48.
    m_engine.seed(static_cast<uint64_t>(seed) ^ Engine::multiplier);
}

int32_t Random::Next(int bits)
{
    return static_cast<int32_t>(static_cast<uint32_t>(m_engine() >> (48 - bits)));
}

int32_t Random::NextInt()
{
    return Next(32);
}

int32_t Random::NextInt(int32_t bound)
{
    if (bound <= 0)
    {
        throw std::invalid_argument("Random::NextInt: bound must be positive");
    }

    int32_t r = Next(31);
    const int32_t m = bound - 1;
    if ((bound & m) == 0)
    {
        // Power of two: take the high bits.
        r = static_cast<int32_t>((static_cast<int64_t>(bound) * static_cast<int64_t>(r)) >> 31);
    }
    else
    {
        // Rejection loop: redraw while u - r + m overflows an int32 (the last, incomplete run of
        // bound values), computed in 64 bits to avoid signed overflow.
        int32_t u = r;
        for (;;)
        {
            r = u % bound;
            if (static_cast<int64_t>(u) - static_cast<int64_t>(r) + static_cast<int64_t>(m) <= INT32_MAX)
            {
                break;
            }
            u = Next(31);
        }
    }
    return r;
}

int32_t Random::NextInt(int32_t min, int32_t max)
{
    // The range wraps like 32-bit int arithmetic; done in unsigned to avoid signed overflow.
    const auto bound = static_cast<int32_t>(static_cast<uint32_t>(max) - static_cast<uint32_t>(min) + 1u);
    return static_cast<int32_t>(static_cast<uint32_t>(NextInt(bound)) + static_cast<uint32_t>(min));
}

int64_t Random::NextLong()
{
    // High half drawn first.
    const int64_t high = Next(32);
    const int64_t low = Next(32);
    return static_cast<int64_t>((static_cast<uint64_t>(high) << 32) + static_cast<uint64_t>(low));
}

bool Random::NextBoolean()
{
    return Next(1) != 0;
}

float Random::NextFloat()
{
    return static_cast<float>(Next(24)) / static_cast<float>(1 << 24);
}

}
