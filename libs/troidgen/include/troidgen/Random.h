#pragma once

#include <cstdint>
#include <random>

namespace troidgen {

/**
 * Seedable random generator behind every random choice of a layout.
 *
 * The state is a std::linear_congruential_engine with the parameters, seeding and draws of the
 * generator the original troidgen ran on, so a seed gives the same layout as the original library
 * (troidgen_tests checks it against golden data). The bounded draws are written out instead of
 * using std::uniform_int_distribution and friends: their algorithms are implementation-defined,
 * so the same seed would give different worlds on different standard libraries.
 *
 * One Random is passed by reference and never reseeded, so one seed reproduces a whole world.
 */
class Random
{
public:
    explicit Random(int64_t seed = 0);

    void SetSeed(int64_t seed);

    /// Any int.
    int32_t NextInt();

    /// [0, bound). bound must be > 0.
    int32_t NextInt(int32_t bound);

    /// [min, max], both inclusive. max must be >= min.
    int32_t NextInt(int32_t min, int32_t max);

    int64_t NextLong();

    bool NextBoolean();

    /// [0, 1), 24 random bits.
    float NextFloat();

private:
    /// 48-bit state: x = (0x5DEECE66D * x + 0xB) mod 2^48.
    using Engine = std::linear_congruential_engine<uint64_t, 0x5DEECE66DULL, 0xBULL, uint64_t(1) << 48>;

    /// The top `bits` bits of the next state, as a two's complement int.
    int32_t Next(int bits);

    Engine m_engine;
};

}
