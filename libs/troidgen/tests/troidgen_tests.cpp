// troidgen tests: the original library's own test mains as assertions, unit checks of the
// port's pieces, and golden comparisons against layouts produced by the original code
// (golden_data.h, see golden/README.md). Plain asserts, no framework; exit code 0 on success.
//
//   troidgen_tests             run every test
//   troidgen_tests --sweep N   also generate Demux worlds for seeds 1..N and fail if any hits a
//                              loop cap (slow; use a Release build)

#include "golden_data.h"

#include "troidgen/troidgen.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <exception>
#include <functional>
#include <limits>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

using namespace troidgen;
namespace golden = troidgen_golden;

namespace {

// ------------------------------------------------------------------------------------------------
// Minimal test harness

int g_checks = 0;
int g_failures = 0;
std::string g_context;

void CheckImpl(bool ok, const char* expression, const char* file, int line)
{
    ++g_checks;
    if (!ok)
    {
        ++g_failures;
        std::printf("FAIL %s:%d: %s [%s]\n", file, line, expression, g_context.c_str());
    }
}

void CheckEqImpl(long long actual, long long expected, const char* expression, const char* file, int line)
{
    ++g_checks;
    if (actual != expected)
    {
        ++g_failures;
        std::printf("FAIL %s:%d: %s: got %lld (0x%llX), expected %lld (0x%llX) [%s]\n", file, line, expression, actual,
            static_cast<unsigned long long>(actual), expected, static_cast<unsigned long long>(expected),
            g_context.c_str());
    }
}

#define CHECK(expression) CheckImpl((expression), #expression, __FILE__, __LINE__)
#define CHECK_EQ(actual, expected) \
    CheckEqImpl(static_cast<long long>(actual), static_cast<long long>(expected), #actual " == " #expected, __FILE__, __LINE__)

template <typename Exception, typename Function>
bool Throws(Function&& function)
{
    try
    {
        function();
    }
    catch (const Exception&)
    {
        return true;
    }
    return false;
}

void RunTest(const char* name, const std::function<void()>& test)
{
    const int failuresBefore = g_failures;
    g_context = name;
    try
    {
        test();
    }
    catch (const std::exception& e)
    {
        ++g_failures;
        std::printf("FAIL %s: unexpected exception: %s [%s]\n", name, e.what(), g_context.c_str());
    }
    std::printf("%-28s %s\n", name, g_failures == failuresBefore ? "ok" : "FAILED");
}

uint32_t Bits(float f)
{
    uint32_t u = 0;
    std::memcpy(&u, &f, sizeof u);
    return u;
}

float FromBits(uint32_t u)
{
    float f = 0.f;
    std::memcpy(&f, &u, sizeof f);
    return f;
}

int IndexOf(const std::vector<Room*>& rooms, const Room* room)
{
    for (std::size_t i = 0; i < rooms.size(); ++i)
    {
        if (rooms[i] == room)
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

int IndexOfLink(const std::vector<Link>& links, const Link* link)
{
    for (std::size_t i = 0; i < links.size(); ++i)
    {
        if (&links[i] == link)
        {
            return static_cast<int>(i);
        }
    }
    return -1;
}

// ------------------------------------------------------------------------------------------------
// Primitives

void TestRandom()
{
    for (const golden::RandomCase& c : golden::kRandomCases)
    {
        g_context = "Random seed " + std::to_string(c.seed);
        Random rng(c.seed);
        for (const int32_t v : c.nextInt)
        {
            CHECK_EQ(rng.NextInt(), v);
        }
        for (const int32_t v : c.nextInt10)
        {
            CHECK_EQ(rng.NextInt(10), v);
        }
        for (const int32_t v : c.nextIntBig)
        {
            CHECK_EQ(rng.NextInt(1610612736), v);
        }
        for (const int32_t v : c.nextInt16)
        {
            CHECK_EQ(rng.NextInt(16), v);
        }
        for (const uint32_t v : c.nextFloatBits)
        {
            CHECK_EQ(Bits(rng.NextFloat()), v);
        }
        for (const bool v : c.nextBool)
        {
            CHECK_EQ(rng.NextBoolean(), v);
        }
        for (const int64_t v : c.nextLong)
        {
            CHECK_EQ(rng.NextLong(), v);
        }
        for (const int32_t v : c.nextIntMinus1To1)
        {
            CHECK_EQ(rng.NextInt(-1, 1), v);
        }
    }

    g_context = "Random misc";
    Random rng(1);
    CHECK(Throws<std::invalid_argument>([&] { rng.NextInt(0); }));
    CHECK(Throws<std::invalid_argument>([&] { rng.NextInt(-5); }));

    // Reseeding restarts the sequence.
    Random a(1234);
    const int32_t first = a.NextInt();
    a.NextInt();
    a.SetSeed(1234);
    CHECK_EQ(a.NextInt(), first);
}

void TestFloatMath()
{
    for (const golden::RoundCase& c : golden::kRoundCases)
    {
        g_context = "FloatMath input bits " + std::to_string(c.inputBits);
        const float input = FromBits(c.inputBits);
        CHECK_EQ(fmath::Round(input), c.rounded);
        CHECK_EQ(fmath::FloatToInt(input), c.truncated);
    }

    g_context = "FloatMath misc";
    CHECK_EQ(Bits(fmath::Signum(-0.f)), Bits(-0.f));
    CHECK_EQ(Bits(fmath::Signum(0.f)), Bits(0.f));
    CHECK(fmath::Signum(-3.5f) == -1.f);
    CHECK(fmath::Signum(0.25f) == 1.f);
    CHECK_EQ(Bits(fmath::Max(-0.f, 0.f)), Bits(0.f));
    CHECK_EQ(Bits(fmath::Max(0.f, -0.f)), Bits(0.f));
    CHECK(fmath::Max(2.f, 1.f) == 2.f);
    CHECK(fmath::Max(1.f, 2.f) == 2.f);
}

void TestVec2Nor()
{
    for (const golden::NorCase& c : golden::kNorCases)
    {
        g_context = "Vec2::Nor (" + std::to_string(FromBits(c.inX)) + ", " + std::to_string(FromBits(c.inY)) + ")";
        Vec2 v(FromBits(c.inX), FromBits(c.inY));
        v.Nor();
        CHECK_EQ(Bits(v.x), c.outX);
        CHECK_EQ(Bits(v.y), c.outY);
    }
}

void TestShuffle()
{
    for (const golden::ShuffleCase& c : golden::kShuffleCases)
    {
        g_context = "Shuffle seed " + std::to_string(c.seed);
        Random rng(c.seed);
        std::vector<int> list;
        for (int i = 0; i < c.size; ++i)
        {
            list.push_back(i);
        }
        Shuffle(list, rng);
        CHECK(list == c.result);
    }
}

// ------------------------------------------------------------------------------------------------
// Original test mains

// Test_RectCollision.
void TestRectCollision()
{
    const Rect r1(0.f, 0.f, 2.f, 2.f);
    const Rect r2(-1.f, -1.f, 2.f, 2.f);
    const Rect r3(3.f, 3.f, 2.f, 2.f);
    const Rect r4(2.f, 2.f, 2.f, 2.f);

    CHECK(r1.CollideWith(r2));
    CHECK(!r1.CollideWith(r3));
    CHECK(!r1.CollideWith(r4));

    CHECK(r2.CollideWith(r1));
    CHECK(!r2.CollideWith(r3));
    CHECK(!r2.CollideWith(r4));

    CHECK(!r3.CollideWith(r1));
    CHECK(!r3.CollideWith(r2));
    CHECK(r3.CollideWith(r4));

    CHECK(!r4.CollideWith(r1));
    CHECK(!r4.CollideWith(r2));
    CHECK(r4.CollideWith(r3));
}

// Test_RectTouching (printed results, turned into assertions).
void TestRectTouching()
{
    const Rect rr(0.f, 0.f, 3.f, 3.f);

    // Diagonal neighbours touch only at a corner.
    CHECK(!rr.IsTouching(Rect(-3.f, 3.f, 3.f, 3.f)));
    CHECK(!rr.IsTouching(Rect(3.f, 3.f, 3.f, 3.f)));
    CHECK(!rr.IsTouching(Rect(-3.f, -3.f, 3.f, 3.f)));
    CHECK(!rr.IsTouching(Rect(3.f, -3.f, 3.f, 3.f)));

    const Rect r5(-3.f, 0.f, 3.f, 3.f);
    CHECK(rr.IsTouching(r5));
    CHECK(!rr.CollideWith(r5));

    // Partial edge, overlap and gap.
    CHECK(rr.IsTouching(Rect(3.f, 2.f, 1.f, 5.f)));
    CHECK(rr.IsTouching(Rect(1.f, 1.f, 1.f, 1.f)));
    CHECK(!rr.IsTouching(Rect(4.f, 0.f, 1.f, 1.f)));
}

// Test_Restrictions: restriction j resolves restriction i exactly when j's bits are a subset of i's.
void TestRestrictions()
{
    const auto fromNumber = [](int n) {
        return RestrictionSet { (n & 1) != 0, (n & 2) != 0, (n & 4) != 0, (n & 8) != 0 };
    };

    for (int i = 0; i < 16; ++i)
    {
        const RestrictionSet base = fromNumber(i);
        for (int j = 0; j < 16; ++j)
        {
            g_context = "Restrictions " + std::to_string(j) + " resolves " + std::to_string(i);
            const RestrictionSet test = fromNumber(j);
            CHECK(test.Resolves(base) == ((i & j) == j));
        }
    }

    g_context = "Restrictions misc";
    const RestrictionSet rs = RestrictionSet::FromString("1000");
    CHECK_EQ(rs.Size(), 4);
    CHECK(rs.Has(0));
    CHECK(!rs.Has(1));
    CHECK(rs.ToString() == "1000");
    CHECK((rs == RestrictionSet { true, false, false, false }));
    CHECK((rs != RestrictionSet { false, false, false, false }));
    CHECK((rs != RestrictionSet::FromString("10000")));
    CHECK(RestrictionSet(3).ToString() == "000");
    CHECK(Throws<std::out_of_range>([&] { (void)rs.Has(4); }));
}

// ------------------------------------------------------------------------------------------------
// Rooms and links

RoomInfo MakeInfo(const char* id, const char* size, const char* links, const char* constraint, int needed)
{
    RoomInfo info;
    info.id = id;
    info.size = ParseRoomSize(size);
    info.linkInfo = ParseRoomLinks(links);
    info.restriction = RestrictionSet::FromString(constraint);
    info.rtype = RoomTypeFromString("common");
    info.neededRooms = needed;
    return info;
}

void CheckLink(const Link& link, float x, float y, Direction direction, const Room* owner)
{
    CHECK(link.relCoord == Vec2(x, y));
    CHECK(link.direction == direction);
    CHECK(link.ownerRoom == owner);
    CHECK(!link.IsConnected());
}

void TestRoomParsing()
{
    CHECK(ParseRoomSize("2x1") == Vec2(2.f, 1.f));
    CHECK(ParseRoomSize("1x4") == Vec2(1.f, 4.f));
    CHECK(Throws<std::invalid_argument>([] { ParseRoomSize("2"); }));
    CHECK(Throws<std::invalid_argument>([] { ParseRoomSize("ax1"); }));

    const std::vector<LinkInfo> links = ParseRoomLinks("0-3-T 0-2-LR  0-0-LRBx");
    CHECK_EQ(links.size(), 6);
    if (links.size() == 6)
    {
        const Vec2 expectedCoords[] = { { 0.f, 3.f }, { 0.f, 2.f }, { 0.f, 2.f }, { 0.f, 0.f }, { 0.f, 0.f }, { 0.f, 0.f } };
        const Direction expectedDirections[] = { Direction::Top, Direction::Left, Direction::Right, Direction::Left,
            Direction::Right, Direction::Down };
        for (std::size_t i = 0; i < 6; ++i)
        {
            CHECK(links[i].relativeCoordinate == expectedCoords[i]);
            CHECK(links[i].direction == expectedDirections[i]);
        }
    }
    CHECK(Throws<std::invalid_argument>([] { ParseRoomLinks("0-0"); }));
    CHECK(Throws<std::invalid_argument>([] { ParseRoomLinks("a-0-T"); }));

    CHECK(DirectionFromChar('T') == Direction::Top);
    CHECK(DirectionFromChar('B') == Direction::Down);
    CHECK(DirectionFromChar('L') == Direction::Left);
    CHECK(DirectionFromChar('R') == Direction::Right);
    CHECK(DirectionFromChar('x') == Direction::NoDir);
    CHECK(RoomTypeFromString("passage") == RoomType::Passage);
    CHECK(RoomTypeFromString("ability") == RoomType::Ability);
    CHECK(RoomTypeFromString("whatever") == RoomType::Common);
}

void TestRoomConstruction()
{
    // Links on every outer side of every border block, in the original's order.
    const Room twoByOne(2.f, 1.f, nullptr);
    CHECK_EQ(twoByOne.links.size(), 6);
    if (twoByOne.links.size() == 6)
    {
        CheckLink(twoByOne.links[0], 0.f, 0.f, Direction::Down, &twoByOne);
        CheckLink(twoByOne.links[1], 0.f, 0.f, Direction::Top, &twoByOne);
        CheckLink(twoByOne.links[2], 0.f, 0.f, Direction::Left, &twoByOne);
        CheckLink(twoByOne.links[3], 1.f, 0.f, Direction::Down, &twoByOne);
        CheckLink(twoByOne.links[4], 1.f, 0.f, Direction::Top, &twoByOne);
        CheckLink(twoByOne.links[5], 1.f, 0.f, Direction::Right, &twoByOne);
    }
    CHECK(!twoByOne.rtype.has_value());
    CHECK(twoByOne.rinfo == nullptr);

    const Room threeByThree(5.f, 6.f, 3.f, 3.f);
    CHECK(threeByThree.position == Vec2(5.f, 6.f));
    CHECK_EQ(threeByThree.links.size(), 12);

    // From a template: its links, in template order.
    const RoomInfo info = MakeInfo("test", "2x1", "0-0-TLB 1-0-TRB", "1000", 3);
    Room room(info);
    room.position.Set(4.f, 7.f);
    CHECK(room.rinfo == &info);
    CHECK(room.restrictionSet == &info.restriction);
    CHECK(room.rtype == RoomType::Common);
    CHECK(room.size == Vec2(2.f, 1.f));
    CHECK_EQ(room.links.size(), 6);
    if (room.links.size() == 6)
    {
        CheckLink(room.links[0], 0.f, 0.f, Direction::Top, &room);
        CheckLink(room.links[1], 0.f, 0.f, Direction::Left, &room);
        CheckLink(room.links[2], 0.f, 0.f, Direction::Down, &room);
        CheckLink(room.links[3], 1.f, 0.f, Direction::Top, &room);
        CheckLink(room.links[4], 1.f, 0.f, Direction::Right, &room);
        CheckLink(room.links[5], 1.f, 0.f, Direction::Down, &room);
    }
    CHECK(room.links[4].GetAbsCoords() == Vec2(5.f, 7.f));
    CHECK(room.HasLinkFacing(Direction::Right));
    CHECK_EQ(room.LinksFacing(Direction::Top).size(), 2);
    CHECK(room.Centroid() == Vec2(5.f, 7.5f));

    // Clone: position, size, links and template; not type, restriction set or game flags.
    room.isVisited = true;
    room.opened = false;
    RoomPool pool;
    Room& clone = pool.Clone(room);
    CHECK(&clone != &room);
    CHECK(clone.position == room.position);
    CHECK(clone.size == room.size);
    CHECK(clone.rinfo == &info);
    CHECK(!clone.rtype.has_value());
    CHECK(clone.restrictionSet == nullptr);
    CHECK(!clone.isVisited);
    CHECK(clone.opened);
    CHECK_EQ(clone.links.size(), room.links.size());
    for (std::size_t i = 0; i < clone.links.size() && i < room.links.size(); ++i)
    {
        CheckLink(clone.links[i], room.links[i].relCoord.x, room.links[i].relCoord.y, room.links[i].direction, &clone);
    }
}

void TestLinks()
{
    const RoomInfo info = MakeInfo("cross", "1x1", "0-0-TLRB", "0000", 1);
    RoomPool pool;
    Room& a = pool.Create(info);
    Room& b = pool.Create(info);
    Room& c = pool.Create(info);
    b.position.Set(1.f, 0.f);  // right of a
    c.position.Set(1.f, 1.f);  // diagonal to a, above b

    // Links: 0 Top, 1 Left, 2 Right, 3 Down.
    CHECK(a.links[2].CanConnect(b.links[1]));
    CHECK(b.links[1].CanConnect(a.links[2]));
    CHECK(!a.links[1].CanConnect(b.links[2]));
    CHECK(!a.links[2].CanConnect(b.links[2]));
    CHECK(!a.links[2].CanConnect(a.links[1]));
    CHECK(b.links[0].CanConnect(c.links[3]));

    const std::vector<LinkPair> ab = a.GetPossibleConnections(b);
    CHECK_EQ(ab.size(), 1);
    CHECK(a.HasPossibleConnection(b));
    CHECK(a.GetPossibleConnections(c).empty());
    CHECK(!a.HasPossibleConnection(c));

    if (!ab.empty())
    {
        LinkPair pair = ab.front();
        CHECK(pair.lA == &a.links[2]);
        CHECK(pair.lB == &b.links[1]);
        pair.Connect();
        CHECK(a.links[2].IsConnected());
        CHECK(b.links[1].IsConnected());
        CHECK(a.links[2].connectedRoom == &b);
        CHECK(a.links[2].connectedLink == &b.links[1]);
        CHECK(b.links[1].connectedLink == &a.links[2]);
        CHECK(a.DirectlyConnectedWith(&b));
        CHECK(b.DirectlyConnectedWith(&a));
        CHECK(!a.DirectlyConnectedWith(&c));

        a.links[2].Disconnect();
        CHECK(!a.links[2].IsConnected());
        CHECK(!b.links[1].IsConnected());
        CHECK(!a.DirectlyConnectedWith(&b));
    }

    // GraphBuilder + LinkBuilder: a-b and b-c touch, a-c only at a corner.
    std::vector<Room*> rooms = { &a, &b, &c };
    const UpperMatrix2D<float> distances = GraphBuilder().Build(rooms);
    CHECK_EQ(a.neighbours.size(), 1);
    CHECK_EQ(b.neighbours.size(), 2);
    CHECK_EQ(c.neighbours.size(), 1);
    CHECK(distances.Get(0, 1) == 1.f);
    CHECK(distances.Get(1, 0) == 1.f);
    CHECK(distances.Get(0, 2) == std::numeric_limits<float>::max());
    CHECK(distances.GetUpper(2, 1) == 1.f);

    Random rng(3);
    LinkBuilder().Generate(rooms, rng);
    CHECK(a.DirectlyConnectedWith(&b));
    CHECK(b.DirectlyConnectedWith(&c));
    CHECK(!a.DirectlyConnectedWith(&c));
}

void TestGroupExtractor()
{
    const RoomInfo open = MakeInfo("open", "1x1", "0-0-TLRB", "0000", 1);
    const RoomInfo locked = MakeInfo("locked", "1x1", "0-0-TLRB", "1000", 1);
    const RoomInfo closed = MakeInfo("closed", "1x1", "0-0-T", "0000", 1);
    RoomPool pool;
    Room& a = pool.Create(open);
    Room& b = pool.Create(locked);
    Room& c = pool.Create(open);
    Room& d = pool.Create(open);
    Room& e = pool.Create(closed);
    b.position.Set(1.f, 0.f);
    c.position.Set(2.f, 0.f);
    d.position.Set(10.f, 10.f);
    e.position.Set(-1.f, 0.f);  // touches a, but its only link faces up

    const std::vector<Room*> rooms = { &a, &b, &c, &d, &e };

    const std::vector<std::vector<Room*>> groups = GroupExtractor().Solve(rooms);
    CHECK_EQ(groups.size(), 3);
    if (groups.size() == 3)
    {
        CHECK((groups[0] == std::vector<Room*> { &a, &b, &c }));
        CHECK((groups[1] == std::vector<Room*> { &d }));
        CHECK((groups[2] == std::vector<Room*> { &e }));
    }

    // Only "0000" rooms: b no longer bridges a and c.
    RoomRestrictionValidator validator(RestrictionSet { false, false, false, false });
    const std::vector<std::vector<Room*>> open0000 = GroupExtractor().Solve(rooms, &validator);
    CHECK_EQ(open0000.size(), 4);
    if (open0000.size() == 4)
    {
        CHECK((open0000[0] == std::vector<Room*> { &a }));
        CHECK((open0000[1] == std::vector<Room*> { &c }));
    }
    CHECK((BiggestGroupFilter().Filter(groups) == std::vector<Room*> { &a, &b, &c }));
    CHECK(BiggestGroupFilter().Filter({}).empty());

    // Overlapping rooms do not connect, even with links that could (here a door inside the
    // 2x1 room faces a door of the 1x1 room that overlaps its right half).
    const RoomInfo innerDoor = MakeInfo("inner door", "2x1", "0-0-R", "0000", 1);
    const RoomInfo leftDoor = MakeInfo("left door", "1x1", "0-0-L", "0000", 1);
    Room& g = pool.Create(innerDoor);
    Room& h = pool.Create(leftDoor);
    g.position.Set(20.f, 0.f);
    h.position.Set(21.f, 0.f);
    CHECK(g.CollideWith(h));
    CHECK(g.HasPossibleConnection(h));
    CHECK_EQ(GroupExtractor().Solve({ &g, &h }).size(), 2);

    // A room listed twice: the original loops forever, the port throws.
    CHECK(Throws<GenerationError>([&] { GroupExtractor().Solve({ &a, &d, &a }); }));
}

void TestRoomPool()
{
    RoomPool pool;
    Room& a = pool.Create(1.f, 1.f, nullptr);
    Room& b = pool.Create(2.f, 2.f, nullptr);
    pool.Create(3.f, 3.f, nullptr);
    CHECK_EQ(pool.Size(), 3);

    pool.RetainOnly({ &a, &b });
    CHECK_EQ(pool.Size(), 2);
    CHECK(b.size == Vec2(2.f, 2.f));

    RoomPool other;
    other.Adopt(pool);
    CHECK_EQ(pool.Size(), 0);
    CHECK_EQ(other.Size(), 2);
    CHECK(a.size == Vec2(1.f, 1.f));
}

void TestOverlapSolver()
{
    // Two rooms on top of each other end up apart; fixed rooms do not move.
    RoomPool pool;
    Random rng(11);
    Room& a = pool.Create(0.f, 0.f, 2.f, 2.f);
    Room& b = pool.Create(0.f, 0.f, 2.f, 2.f);
    Room& fixed = pool.Create(1.f, 0.f, 2.f, 2.f);
    const std::vector<Room*> fixedRooms = { &fixed };

    OverlapSolverConfig config;
    config.resolution = 1;
    const std::vector<Room*> result = OverlapSolver().Solve(config, { &a, &b }, &fixedRooms, pool, rng);
    CHECK_EQ(result.size(), 3);
    if (result.size() == 3)
    {
        CHECK(result[0] != &a && result[1] != &b);
        CHECK(result[2] == &fixed);
        CHECK(fixed.position == Vec2(1.f, 0.f));
        CHECK(a.position == Vec2(0.f, 0.f));
        for (std::size_t i = 0; i < result.size(); ++i)
        {
            for (std::size_t j = i + 1; j < result.size(); ++j)
            {
                CHECK(!result[i]->CollideWith(*result[j]));
            }
        }
    }

    // The pass cap turns an endless loop into an error: rooms bigger than the enclosing rect
    // keep being clamped back onto each other.
    OverlapSolverConfig tight;
    tight.resolution = 1;
    tight.enclosingRect = Rect(0.f, 0.f, 1.f, 1.f);
    tight.maxPasses = 200;
    CHECK(Throws<GenerationError>([&] { OverlapSolver().Solve(tight, { &a, &b }, nullptr, pool, rng); }));
}

// ------------------------------------------------------------------------------------------------
// Scenarios mirrored from tests/golden/GoldenHarness.java

struct Caps
{
    int maxPasses;
    int maxIterations;
};

const Caps kDefaultCaps { OverlapSolverConfig {}.maxPasses, LayoutBuilderConfig {}.maxIterations };

// Small caps for the seeds the original never finishes, so the test does not take long.
const Caps kHangCaps { 5000, 1000 };

struct LayoutResult
{
    std::vector<Room*> rooms;
    int startRoom = -1;
};

using Scenario = std::function<LayoutResult(RoomPool&, Random&, const Caps&)>;

void ApplyCaps(LayoutBuilderConfig& config, const Caps& caps)
{
    config.osc.maxPasses = caps.maxPasses;
    config.maxIterations = caps.maxIterations;
}

// emitRandomRoomLayout: three chained Generate calls, then graph and links.
LayoutResult RandomRoomScenario(bool smallEnclosing, RoomPool& pool, Random& rng, const Caps& caps)
{
    const LayoutBuilder builder {};
    LayoutBuilderConfig config;
    config.osc.separationParameter = 1.f;
    config.osc.resolution = 1;
    if (smallEnclosing)
    {
        config.osc.enableTweakNearSeparation = false;
        config.osc.enclosingRect = Rect(-20.f, -15.f, 40.f, 30.f);
    }
    else
    {
        config.osc.enableTweakNearSeparation = true;
        config.osc.enclosingRect = Rect(-20.f, -15.f, 150.f, 150.f);
    }
    config.spawnRect = Rect(-8.f, -8.f, 10.f, 10.f);
    ApplyCaps(config, caps);

    RandomRoomProvider provider(1, 4);
    MinSizeRoomGroupValidator min10(10);
    std::vector<Room*> result = builder.Generate(config, provider, min10, pool, rng);
    config.spawnRect.position.y += 3.f;
    MinSizeRoomGroupValidator min20(20);
    result = builder.Generate(config, provider, min20, result, pool, rng);
    config.spawnRect.position.x -= 3.f;
    MinSizeRoomGroupValidator min30(30);
    result = builder.Generate(config, provider, min30, result, pool, rng);

    GraphBuilder().Build(result);
    LinkBuilder().Generate(result, rng);
    return { result, -1 };
}

// emitResolution64Layout: one Generate call with the default overlap settings (resolution 64).
LayoutResult Resolution64Scenario(RoomPool& pool, Random& rng, const Caps& caps)
{
    const LayoutBuilder builder {};
    LayoutBuilderConfig config;
    config.spawnRect = Rect(-8.f, -8.f, 10.f, 10.f);
    config.osc = OverlapSolverConfig {};
    config.osc.enclosingRect = Rect(-20.f, -15.f, 40.f, 30.f);
    ApplyCaps(config, caps);

    RandomRoomProvider provider(1, 4);
    MinSizeRoomGroupValidator min6(6);
    return { builder.Generate(config, provider, min6, pool, rng), -1 };
}

// The Demux room catalog: map properties of demux/game/core/assets/maps/*.tmx, sorted by id.
std::vector<RoomInfo> BuildDemuxCatalog()
{
    std::vector<RoomInfo> catalog;
    catalog.push_back(MakeInfo("0000-common_1x1-a", "1x1", "0-0-TLRB", "0000", 1));
    catalog.push_back(MakeInfo("0000-common_1x1-b", "1x1", "0-0-TLR", "0000", 3));
    catalog.push_back(MakeInfo("0000-common_2x2", "2x2", "0-0-BL 1-0-BR 0-1-LT 1-1-TR", "0000", 3));
    catalog.push_back(MakeInfo("0000-common_4x1", "4x1", "0-0-TLB 1-0-TB 2-0-TB 3-0-TBR", "0000", 3));
    catalog.push_back(MakeInfo("0000_common_2x1", "2x1", "0-0-TLB 1-0-TRB", "0000", 3));
    catalog.push_back(MakeInfo("1000-common_1x1-a", "1x1", "0-0-TLRB", "1000", 3));
    catalog.push_back(MakeInfo("1000_common_1x4", "1x4", "0-3-T 0-2-LR 0-0-LRB", "1000", 2));
    catalog.push_back(MakeInfo("1000_common_2x1", "2x1", "0-0-TLB 1-0-TRB", "1000", 6));
    return catalog;
}

// Tmx.GetRoomsOfTypeFitting.
void AddRoomsFitting(ExactRoomProvider& provider, const std::vector<RoomInfo>& catalog, const RestrictionSet& rs)
{
    for (const RoomInfo& info : catalog)
    {
        if (info.rtype == RoomType::Common && info.restriction.Resolves(rs))
        {
            provider.Add(info);
        }
    }
}

// Tmx.GetRoomsOfTypeAndRestriction.
void AddRoomsExactly(ExactRoomProvider& provider, const std::vector<RoomInfo>& catalog, const RestrictionSet& rs)
{
    for (const RoomInfo& info : catalog)
    {
        if (info.rtype == RoomType::Common && info.restriction == rs)
        {
            provider.Add(info);
        }
    }
}

void AddNotAdded(std::vector<Room*>& result, const std::vector<Room*>& tmp)
{
    for (Room* room : tmp)
    {
        if (IndexOf(result, room) < 0)
        {
            result.push_back(room);
        }
    }
}

// MultipleConstraintComposer.compose (Demux).
std::vector<Room*> ComposeDemux(const std::vector<RoomInfo>& catalog, RoomPool& pool, Random& rng, const Caps& caps)
{
    const LayoutBuilder builder {};
    LayoutBuilderConfig config;
    config.spawnRect = Rect(-30.f, -30.f, 30.f, 30.f);
    config.numIterations = 20;

    config.osc.separationParameter = 1.f;
    config.osc.enableTweakNearSeparation = true;
    config.osc.resolution = 1;
    config.osc.enclosingRect = Rect(-20.f, -15.f, 150.f, 150.f);

    config.spawnRect = Rect(-8.f, -8.f, 30.f, 30.f);
    ApplyCaps(config, caps);

    const RestrictionSet rs1 { false, false, false, false };
    const RestrictionSet rs2 { true, false, false, false };

    // The loops below end in the original; the guard only stops a broken port from spinning.
    int rounds = 0;
    const auto guard = [&rounds] {
        if (++rounds > 1000)
        {
            throw GenerationError("ComposeDemux: too many rounds");
        }
    };

    std::vector<Room*> result;
    {
        ExactRoomProvider provider;
        AddRoomsFitting(provider, catalog, rs1);
        ExactRoomProviderValidator validator(provider);
        result = builder.Generate(config, provider, validator, pool, rng);
    }

    const float k = 0.0001f;

    while (result.size() < 10)
    {
        guard();
        ExactRoomProvider provider;
        AddRoomsFitting(provider, catalog, rs1);
        ExactRoomProviderValidator validator(provider);
        result = builder.Generate(config, provider, validator, result, pool, rng);
    }

    const std::vector<Room*> tmp = result;

    while (result.size() < 20)
    {
        guard();
        config.spawnRect.position.x -= k;
        config.spawnRect.position.y -= k;
        config.osc.enclosingRect.position.x -= k;
        config.osc.enclosingRect.position.y -= k;
        ExactRoomProvider provider;
        AddRoomsExactly(provider, catalog, rs2);
        AddNotAdded(result, tmp);
        ExactRoomProviderValidator validator(provider);
        result = builder.Generate(config, provider, validator, result, pool, rng);
    }

    while (result.size() < 40)
    {
        guard();
        config.spawnRect.position.x += k;
        config.spawnRect.position.y += k;
        config.osc.enclosingRect.position.x += k;
        config.osc.enclosingRect.position.y += k;
        ExactRoomProvider provider;
        AddRoomsExactly(provider, catalog, rs2);
        AddNotAdded(result, tmp);
        ExactRoomProviderValidator validator(provider);
        result = builder.Generate(config, provider, validator, result, pool, rng);
    }

    return result;
}

// emitDemuxLayout: compose, graph, links, then RestartGameScreen's start room pick.
LayoutResult DemuxScenario(const std::vector<RoomInfo>& catalog, RoomPool& pool, Random& rng, const Caps& caps)
{
    std::vector<Room*> result = ComposeDemux(catalog, pool, rng, caps);

    GraphBuilder().Build(result);
    LinkBuilder().Generate(result, rng);

    RoomRestrictionValidator only0000(RestrictionSet { false, false, false, false });
    const std::vector<std::vector<Room*>> startGroups = GroupExtractor().Solve(result, &only0000);
    std::vector<Room*> start = BiggestGroupFilter().Filter(startGroups);
    Shuffle(start, rng);
    if (start.empty())
    {
        throw GenerationError("DemuxScenario: no 0000 room");
    }
    return { result, IndexOf(result, start.front()) };
}

void CompareLayout(const golden::LayoutCase& expected, const LayoutResult& actual, Random& rng)
{
    const std::vector<Room*>& rooms = actual.rooms;

    CHECK_EQ(rooms.size(), expected.rooms.size());
    for (std::size_t i = 0; i < rooms.size() && i < expected.rooms.size(); ++i)
    {
        const Room& room = *rooms[i];
        const golden::GoldenRoom& g = expected.rooms[i];
        const std::string id = room.rinfo != nullptr ? room.rinfo->id : std::string();
        CHECK(id == g.id);
        CHECK_EQ(Bits(room.position.x), g.x);
        CHECK_EQ(Bits(room.position.y), g.y);
        CHECK_EQ(Bits(room.size.x), g.w);
        CHECK_EQ(Bits(room.size.y), g.h);
    }

    std::vector<golden::GoldenLink> links;
    for (std::size_t i = 0; i < rooms.size(); ++i)
    {
        const std::vector<Link>& roomLinks = rooms[i]->links;
        for (std::size_t j = 0; j < roomLinks.size(); ++j)
        {
            const Link& link = roomLinks[j];
            if (link.connectedRoom != nullptr || link.connectedLink != nullptr)
            {
                const int toRoom = IndexOf(rooms, link.connectedRoom);
                const int toLink = link.connectedRoom != nullptr ? IndexOfLink(link.connectedRoom->links, link.connectedLink) : -1;
                links.push_back({ static_cast<int>(i), static_cast<int>(j), toRoom, toLink });
            }
        }
    }

    CHECK_EQ(links.size(), expected.links.size());
    for (std::size_t i = 0; i < links.size() && i < expected.links.size(); ++i)
    {
        const golden::GoldenLink& a = links[i];
        const golden::GoldenLink& e = expected.links[i];
        CHECK(a.room == e.room && a.link == e.link && a.toRoom == e.toRoom && a.toLink == e.toLink);
    }

    CHECK_EQ(actual.startRoom, expected.startRoom);
    CHECK_EQ(rng.NextInt(), expected.nextIntAfter);
}

void RunGoldenScenario(const char* name, const std::vector<golden::LayoutCase>& cases,
    const std::vector<int64_t>& originalHangs, const Scenario& scenario)
{
    for (const golden::LayoutCase& c : cases)
    {
        g_context = std::string(name) + " seed " + std::to_string(c.seed);
        RoomPool pool;
        Random rng(c.seed);
        const LayoutResult result = scenario(pool, rng, kDefaultCaps);
        CompareLayout(c, result, rng);
    }

    // The original never finishes these seeds; the port must stop with GenerationError.
    for (const int64_t seed : originalHangs)
    {
        g_context = std::string(name) + " seed " + std::to_string(seed) + " (the original hangs)";
        RoomPool pool;
        Random rng(seed);
        CHECK(Throws<GenerationError>([&] { scenario(pool, rng, kHangCaps); }));
    }
}

void TestGoldenRandomRooms()
{
    RunGoldenScenario("random rooms", golden::kRandomRoomLayouts, golden::kRandomRoomLayoutsOriginalHangs,
        [](RoomPool& pool, Random& rng, const Caps& caps) { return RandomRoomScenario(false, pool, rng, caps); });
}

void TestGoldenSmallEnclosing()
{
    RunGoldenScenario("small enclosing", golden::kSmallEnclosingLayouts, golden::kSmallEnclosingLayoutsOriginalHangs,
        [](RoomPool& pool, Random& rng, const Caps& caps) { return RandomRoomScenario(true, pool, rng, caps); });
}

void TestGoldenResolution64()
{
    RunGoldenScenario("resolution 64", golden::kResolution64Layouts, golden::kResolution64LayoutsOriginalHangs,
        [](RoomPool& pool, Random& rng, const Caps& caps) { return Resolution64Scenario(pool, rng, caps); });
}

void TestGoldenDemux()
{
    const std::vector<RoomInfo> catalog = BuildDemuxCatalog();
    RunGoldenScenario("demux", golden::kDemuxLayouts, golden::kDemuxLayoutsOriginalHangs,
        [&catalog](RoomPool& pool, Random& rng, const Caps& caps) { return DemuxScenario(catalog, pool, rng, caps); });

    // The layout builder keeps only the rooms of the final layouts, not every attempt's rooms.
    g_context = "demux pool size";
    RoomPool pool;
    Random rng(1);
    const LayoutResult result = DemuxScenario(catalog, pool, rng, kDefaultCaps);
    CHECK(pool.Size() >= result.rooms.size());
    CHECK(pool.Size() < 1000);
}

void TestDemuxSweep(int seeds)
{
    const std::vector<RoomInfo> catalog = BuildDemuxCatalog();
    int failures = 0;
    for (int seed = 1; seed <= seeds; ++seed)
    {
        g_context = "demux sweep seed " + std::to_string(seed);
        RoomPool pool;
        Random rng(seed);
        try
        {
            const LayoutResult result = DemuxScenario(catalog, pool, rng, kDefaultCaps);
            CHECK(result.rooms.size() >= 40);
            CHECK(result.startRoom >= 0);
        }
        catch (const GenerationError& e)
        {
            ++failures;
            std::printf("  seed %d: %s\n", seed, e.what());
        }
    }
    std::printf("  %d of %d seeds hit a loop cap\n", failures, seeds);
    CHECK_EQ(failures, 0);
}

}

int main(int argc, char** argv)
{
    int sweepSeeds = 0;
    for (int i = 1; i < argc; ++i)
    {
        if (std::string(argv[i]) == "--sweep" && i + 1 < argc)
        {
            sweepSeeds = std::atoi(argv[++i]);
        }
    }

    RunTest("Random", TestRandom);
    RunTest("FloatMath", TestFloatMath);
    RunTest("Vec2::Nor", TestVec2Nor);
    RunTest("Shuffle", TestShuffle);
    RunTest("Rect collision", TestRectCollision);
    RunTest("Rect touching", TestRectTouching);
    RunTest("Restrictions", TestRestrictions);
    RunTest("Room parsing", TestRoomParsing);
    RunTest("Room construction", TestRoomConstruction);
    RunTest("Links", TestLinks);
    RunTest("GroupExtractor", TestGroupExtractor);
    RunTest("RoomPool", TestRoomPool);
    RunTest("OverlapSolver", TestOverlapSolver);
    RunTest("Golden: random rooms", TestGoldenRandomRooms);
    RunTest("Golden: small enclosing", TestGoldenSmallEnclosing);
    RunTest("Golden: resolution 64", TestGoldenResolution64);
    RunTest("Golden: demux", TestGoldenDemux);
    if (sweepSeeds > 0)
    {
        RunTest("Demux sweep", [sweepSeeds] { TestDemuxSweep(sweepSeeds); });
    }

    std::printf("\n%d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
