#pragma once

// Types of the tables in golden_data.h, which is generated from the original troidgen by
// tests/golden/generate.sh. Floats are stored as their IEEE bit patterns so comparisons are exact.

#include <cstdint>
#include <vector>

namespace troidgen_golden {

/// One generator seeded with seed, drawn in this order.
struct RandomCase
{
    int64_t seed;
    std::vector<int32_t> nextInt;           // nextInt()
    std::vector<int32_t> nextInt10;         // nextInt(10)
    std::vector<int32_t> nextIntBig;        // nextInt(1610612736), exercises the rejection loop
    std::vector<int32_t> nextInt16;         // nextInt(16), power-of-two path
    std::vector<uint32_t> nextFloatBits;    // nextFloat()
    std::vector<bool> nextBool;             // nextBoolean()
    std::vector<int64_t> nextLong;          // nextLong()
    std::vector<int32_t> nextIntMinus1To1;  // RNG.nextInt(-1, 1)
};

/// fmath::Round and fmath::FloatToInt of the same float.
struct RoundCase
{
    uint32_t inputBits;
    int32_t rounded;
    int32_t truncated;
};

/// Vec2.nor() of (inX, inY).
struct NorCase
{
    uint32_t inX;
    uint32_t inY;
    uint32_t outX;
    uint32_t outY;
};

/// Util.shuffle of 0..size-1 with the generator seeded with seed.
struct ShuffleCase
{
    int64_t seed;
    int size;
    std::vector<int> result;
};

struct GoldenRoom
{
    const char* id;  // RoomInfo id, "" for rooms without a template
    uint32_t x;
    uint32_t y;
    uint32_t w;
    uint32_t h;
};

/// Link `link` of room `room` points at link `toLink` of room `toRoom` (indices into the layout's
/// room list and the room's link list; -1 when the target is not in the list). Listed for every
/// link with a connection, in room then link order.
struct GoldenLink
{
    int room;
    int link;
    int toRoom;
    int toLink;
};

struct LayoutCase
{
    int64_t seed;
    std::vector<GoldenRoom> rooms;
    std::vector<GoldenLink> links;
    /// Index of the start room, -1 for scenarios without one.
    int startRoom;
    /// Next nextInt() of the generator after the scenario: checks that the same amount of random
    /// numbers was consumed.
    int32_t nextIntAfter;
};

}
