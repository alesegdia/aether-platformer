// Generates tests/golden_data.h from the ORIGINAL Java troidgen, so the C++ port can be
// checked against it bit for bit. See tests/golden/README.md for how to run it.
//
// Two things make the Java library deterministic here without changing its sources:
//
// 1. Seeding. LayoutBuilder.generate() replaces the global RNG.rng with an unseeded
//    "new RNG()" and then calls the group validator before it uses the RNG. Every validator
//    passed to generate() is wrapped in SeedingValidator, whose first call puts back one shared,
//    seeded RNG. The whole run is therefore a single java.util.Random stream, which is exactly
//    what the C++ port does (one troidgen::Random passed by reference, never reseeded).
//
// 2. Hashtable order. ExactRoomProvider keeps a Hashtable<RoomInfo, Integer> and RoomInfo does
//    not override hashCode, so the original iterates it in identity-hash (per run) order. Here
//    the room infos are OrderedRoomInfo, whose hash makes Hashtable iterate in insertion order
//    (capacity 11, buckets walked from the highest index down; hashes 10, 9, 8... and fewer than
//    9 entries per table, so no rehash). The C++ ExactRoomProvider iterates in insertion order.

import com.alesegdia.troidgen.*;
import com.alesegdia.troidgen.restriction.RestrictionSet;
import com.alesegdia.troidgen.room.*;
import com.alesegdia.troidgen.util.*;

import java.util.*;

public class GoldenHarness {

    static RNG shared;

    static void seed(long s) {
        shared = new RNG();
        shared.setSeed(s);
        RNG.rng = shared;
    }

    static class SeedingValidator implements IRoomGroupValidator {
        private final IRoomGroupValidator inner;
        private boolean first = true;

        SeedingValidator(IRoomGroupValidator inner) {
            this.inner = inner;
        }

        @Override
        public boolean validate(List<Room> group) {
            if (first) {
                RNG.rng = shared;
                first = false;
            }
            return inner.validate(group);
        }
    }

    static class OrderedRoomInfo extends RoomInfo {
        final int hash;

        OrderedRoomInfo(int hash) {
            this.hash = hash;
        }

        @Override
        public int hashCode() {
            return hash;
        }
    }

    // ---------------------------------------------------------------------------------------
    // Demux room catalog: the map properties of demux/game/core/assets/maps/*.tmx, sorted by id.
    // Parsing mirrors com.alesegdia.demux.assets.TmxRoomInfoLoader.

    static final List<RoomInfo> infos = new ArrayList<>();

    static void addInfo(String id, String size, String links, String constraint, String type, int needed) {
        OrderedRoomInfo ri = new OrderedRoomInfo(10 - infos.size());
        String[] sz = size.split("x");
        ri.size = new Vec2(Float.parseFloat(sz[0]), Float.parseFloat(sz[1]));
        ri.linkInfo = new LinkedList<>();
        for (String s : links.split(" ")) {
            String[] parts = s.split("-");
            int xblock = Integer.parseInt(parts[0]);
            int yblock = Integer.parseInt(parts[1]);
            for (String side : parts[2].split("")) {
                if (side.length() == 0) continue;
                char c = side.charAt(0);
                if (c == 'T' || c == 'B' || c == 'L' || c == 'R') {
                    LinkInfo li = new LinkInfo();
                    li.relativeCoordinate.Set(xblock, yblock);
                    li.direction = Direction.getFromChar(c);
                    ri.linkInfo.add(li);
                }
            }
        }
        ri.restriction = RestrictionSet.FromString(constraint);
        ri.rtype = RoomType.FromString(type);
        ri.neededRooms = needed;
        ri.id = id;
        infos.add(ri);
    }

    static void buildCatalog() {
        addInfo("0000-common_1x1-a", "1x1", "0-0-TLRB", "0000", "common", 1);
        addInfo("0000-common_1x1-b", "1x1", "0-0-TLR", "0000", "common", 3);
        addInfo("0000-common_2x2", "2x2", "0-0-BL 1-0-BR 0-1-LT 1-1-TR", "0000", "common", 3);
        addInfo("0000-common_4x1", "4x1", "0-0-TLB 1-0-TB 2-0-TB 3-0-TBR", "0000", "common", 3);
        addInfo("0000_common_2x1", "2x1", "0-0-TLB 1-0-TRB", "0000", "common", 3);
        addInfo("1000-common_1x1-a", "1x1", "0-0-TLRB", "1000", "common", 3);
        addInfo("1000_common_1x4", "1x4", "0-3-T 0-2-LR 0-0-LRB", "1000", "common", 2);
        addInfo("1000_common_2x1", "2x1", "0-0-TLB 1-0-TRB", "1000", "common", 6);
    }

    // Tmx.GetRoomsOfTypeFitting / GetRoomsOfTypeAndRestriction over the catalog.
    static List<Room> roomsFitting(RestrictionSet rs) {
        List<Room> lr = new LinkedList<>();
        for (RoomInfo ri : infos) {
            Room r = new Room(ri);
            if (r.rtype == RoomType.COMMON && r.rinfo.restriction.resolves(rs)) lr.add(r);
        }
        return lr;
    }

    static List<Room> roomsExactly(RestrictionSet rs) {
        List<Room> lr = new LinkedList<>();
        for (RoomInfo ri : infos) {
            Room r = new Room(ri);
            if (r.rtype == RoomType.COMMON && r.rinfo.restriction.equals(rs)) lr.add(r);
        }
        return lr;
    }

    // com.alesegdia.demux.map.MultipleConstraintComposer.compose, with the validators wrapped.
    static List<Room> composeDemux() {
        LayoutBuilder lb = new LayoutBuilder();
        LayoutBuilderConfig lbc = new LayoutBuilderConfig();
        lbc.spawnRect = new Rect(-30, -30, 30, 30);
        lbc.numIterations = 20;

        OverlapSolverConfig osc = new OverlapSolverConfig();
        osc.separationParameter = 1f;
        osc.enableTweakNearSeparation = true;
        osc.resolution = 1;
        osc.enclosingRect = new Rect(-20, -15, 150, 150);

        lbc.osc = osc;
        lbc.spawnRect = new Rect(-8, -8, 30, 30);

        RestrictionSet rs1 = new RestrictionSet(4, false, false, false, false);
        RestrictionSet rs2 = new RestrictionSet(4, true, false, false, false);

        ExactRoomProvider mrp = new ExactRoomProvider();
        mrp.addAll(roomsFitting(rs1));

        List<Room> result = lb.generate(lbc, mrp, new SeedingValidator(new ExactRoomProviderValidator(mrp)));

        float k = 0.0001f;

        while (result.size() < 10) {
            mrp = new ExactRoomProvider();
            mrp.addAll(roomsFitting(rs1));
            result = lb.generate(lbc, mrp, new SeedingValidator(new ExactRoomProviderValidator(mrp)), result);
        }

        List<Room> tmp = new LinkedList<>(result);

        while (result.size() < 20) {
            lbc.spawnRect.position.x -= k;
            lbc.spawnRect.position.y -= k;
            osc.enclosingRect.position.x -= k;
            osc.enclosingRect.position.y -= k;
            mrp = new ExactRoomProvider();
            mrp.addAll(roomsExactly(rs2));
            result = addNotAdded(result, tmp);
            result = lb.generate(lbc, mrp, new SeedingValidator(new ExactRoomProviderValidator(mrp)), result);
        }

        while (result.size() < 40) {
            lbc.spawnRect.position.x += k;
            lbc.spawnRect.position.y += k;
            osc.enclosingRect.position.x += k;
            osc.enclosingRect.position.y += k;
            mrp = new ExactRoomProvider();
            mrp.addAll(roomsExactly(rs2));
            result = addNotAdded(result, tmp);
            result = lb.generate(lbc, mrp, new SeedingValidator(new ExactRoomProviderValidator(mrp)), result);
        }

        return result;
    }

    static List<Room> addNotAdded(List<Room> result, List<Room> tmp) {
        for (Room r : tmp) {
            if (!result.contains(r)) result.add(r);
        }
        return result;
    }

    // ---------------------------------------------------------------------------------------
    // Output helpers.

    static StringBuilder out = new StringBuilder();

    static void p(String s) {
        out.append(s).append('\n');
    }

    static String hexBits(float f) {
        return String.format("0x%08Xu", Float.floatToRawIntBits(f));
    }

    // C++ int literal. "-2147483648" is the negation of a literal that does not fit in int, which
    // MSVC types as unsigned (warning C4146 and a narrowing error in braces).
    static String i32(int v) {
        return v == Integer.MIN_VALUE ? "(-2147483647 - 1)" : Integer.toString(v);
    }

    static String i64(long v) {
        return v == Long.MIN_VALUE ? "(-9223372036854775807LL - 1)" : v + "LL";
    }

    static void emitLayout(long seed, List<Room> rooms, int startRoom) {
        p("    {");
        p("        " + seed + "LL,");
        p("        {");
        for (Room r : rooms) {
            String id = r.rinfo != null ? "\"" + r.rinfo.id + "\"" : "\"\"";
            p("            { " + id + ", " + hexBits(r.position.x) + ", " + hexBits(r.position.y) + ", "
                    + hexBits(r.size.x) + ", " + hexBits(r.size.y) + " }, // " + r.position.x + ", "
                    + r.position.y + ", " + r.size.x + "x" + r.size.y);
        }
        p("        },");
        p("        {");
        for (int i = 0; i < rooms.size(); i++) {
            Room r = rooms.get(i);
            for (int j = 0; j < r.links.size(); j++) {
                Link l = r.links.get(j);
                if (l.connectedRoom != null || l.connectedLink != null) {
                    int toRoom = rooms.indexOf(l.connectedRoom);
                    int toLink = l.connectedRoom != null ? l.connectedRoom.links.indexOf(l.connectedLink) : -1;
                    p("            { " + i + ", " + j + ", " + toRoom + ", " + toLink + " },");
                }
            }
        }
        p("        },");
        p("        " + startRoom + ",");
        p("        " + i32(shared.nextInt()) + ",");
        p("    },");
    }

    // ---------------------------------------------------------------------------------------

    static void emitRandom() {
        long[] seeds = { 0L, 42L, -123456789L, 0x5DEECE66DL };
        p("inline const std::vector<RandomCase> kRandomCases = {");
        for (long s : seeds) {
            RNG r = new RNG();
            r.setSeed(s);
            StringBuilder sb = new StringBuilder();
            sb.append("    { ").append(s).append("LL, {");
            for (int i = 0; i < 4; i++) sb.append(i32(r.nextInt())).append(", ");
            sb.append("}, {");
            for (int i = 0; i < 6; i++) sb.append(r.nextInt(10)).append(", ");
            sb.append("}, {");
            for (int i = 0; i < 6; i++) sb.append(r.nextInt(1610612736)).append(", ");
            sb.append("}, {");
            for (int i = 0; i < 4; i++) sb.append(r.nextInt(16)).append(", ");
            sb.append("}, {");
            for (int i = 0; i < 4; i++) sb.append(hexBits(r.nextFloat())).append(", ");
            sb.append("}, {");
            for (int i = 0; i < 4; i++) sb.append(r.nextBoolean()).append(", ");
            sb.append("}, {");
            for (int i = 0; i < 2; i++) sb.append(i64(r.nextLong())).append(", ");
            sb.append("}, {");
            for (int i = 0; i < 6; i++) sb.append(r.nextInt(-1, 1)).append(", ");
            sb.append("} },");
            p(sb.toString());
        }
        p("};");
        p("");
    }

    static void emitRound() {
        float[] inputs = { 0.5f, -0.5f, 1.5f, -1.5f, 2.5f, -2.5f, 0.49999997f, -0.49999997f, 8388609.0f,
                -8388609.0f, 1e10f, -1e10f, Float.NaN, 3.7f, -3.7f, 0.0f, -0.0f, 21.9999f, -8.0001f };
        p("inline const std::vector<RoundCase> kRoundCases = {");
        for (float f : inputs) {
            p("    { " + hexBits(f) + ", " + i32(Math.round(f)) + ", " + i32((int) f) + " }, // " + f);
        }
        p("};");
        p("");
    }

    static void emitNor() {
        float[][] inputs = { { 3f, 4f }, { -1f, 1f }, { 0.2f, -5f }, { 7.25f, 0.125f } };
        p("inline const std::vector<NorCase> kNorCases = {");
        for (float[] in : inputs) {
            Vec2 v = new Vec2(in[0], in[1]);
            v.nor();
            p("    { " + hexBits(in[0]) + ", " + hexBits(in[1]) + ", " + hexBits(v.x) + ", " + hexBits(v.y)
                    + " }, // (" + in[0] + ", " + in[1] + ") -> (" + v.x + ", " + v.y + ")");
        }
        p("};");
        p("");
    }

    static void emitShuffle() {
        long[] seeds = { 7L, 99L };
        int[] sizes = { 10, 3 };
        p("inline const std::vector<ShuffleCase> kShuffleCases = {");
        for (int c = 0; c < seeds.length; c++) {
            seed(seeds[c]);
            List<Integer> l = new LinkedList<>();
            for (int i = 0; i < sizes[c]; i++) l.add(i);
            Util.shuffle(l);
            StringBuilder sb = new StringBuilder("    { " + seeds[c] + "LL, " + sizes[c] + ", {");
            for (int v : l) sb.append(v).append(", ");
            sb.append("} },");
            p(sb.toString());
        }
        p("};");
        p("");
    }

    // Random rooms, three chained generate() calls (10, 20 and 30 rooms), then graph + links.
    // smallEnclosing = true is Test_LayoutBuilder's setup (enclosing 40x30, no size tweak); the
    // original never finishes it (OverlapSolver clamp bug). false uses the Demux overlap settings.
    static void emitRandomRoomLayout(long s, boolean smallEnclosing) {
        seed(s);
        LayoutBuilder lb = new LayoutBuilder();
        LayoutBuilderConfig lbc = new LayoutBuilderConfig();
        OverlapSolverConfig osc = new OverlapSolverConfig();
        osc.separationParameter = 1f;
        osc.resolution = 1;
        if (smallEnclosing) {
            osc.enableTweakNearSeparation = false;
            osc.enclosingRect = new Rect(-20, -15, 40, 30);
        } else {
            osc.enableTweakNearSeparation = true;
            osc.enclosingRect = new Rect(-20, -15, 150, 150);
        }
        lbc.osc = osc;
        lbc.spawnRect = new Rect(-8, -8, 10, 10);

        IRoomProvider roomProvider = new RandomRoomProvider(1, 4);
        List<Room> result = lb.generate(lbc, roomProvider, new SeedingValidator(new MinSizeRoomGroupValidator(10)));
        lbc.spawnRect.position.y += 3;
        result = lb.generate(lbc, roomProvider, new SeedingValidator(new MinSizeRoomGroupValidator(20)), result);
        lbc.spawnRect.position.x -= 3;
        result = lb.generate(lbc, roomProvider, new SeedingValidator(new MinSizeRoomGroupValidator(30)), result);

        new GraphBuilder().build(result);
        new LinkBuilder().generate(result);
        emitLayout(s, result, -1);
    }

    // One generate() call at the library's default resolution (64), which exercises the scaling
    // and, from the second iteration on, the fixed-room quirk (fixed rooms are divided by the
    // resolution again at the end of OverlapSolver.solve).
    static void emitResolution64Layout(long s) {
        seed(s);
        LayoutBuilder lb = new LayoutBuilder();
        LayoutBuilderConfig lbc = new LayoutBuilderConfig();
        lbc.spawnRect = new Rect(-8, -8, 10, 10);
        lbc.osc = new OverlapSolverConfig();
        lbc.osc.enclosingRect = new Rect(-20, -15, 40, 30);
        IRoomProvider roomProvider = new RandomRoomProvider(1, 4);
        List<Room> result = lb.generate(lbc, roomProvider, new SeedingValidator(new MinSizeRoomGroupValidator(6)));
        emitLayout(s, result, -1);
    }

    // The Demux game: MultipleConstraintComposer, then RestartGameScreen.show() up to the start room.
    static void emitDemuxLayout(long s) {
        seed(s);
        List<Room> result = composeDemux();

        new GraphBuilder().build(result);
        new LinkBuilder().generate(result);

        RestrictionSet rs0000 = new RestrictionSet(4, false, false, false, false);
        List<List<Room>> startRooms = new GroupExtractor().solve(result, new RoomRestrictionValidator(rs0000));
        List<Room> start = new BiggestGroupFilter().filter(startRooms);
        Util.shuffle(start);
        Room r = start.get(0);

        emitLayout(s, result, result.indexOf(r));
    }

    // One section or case per run, so generate.sh can put a timeout on every case: some seeds
    // never finish in the original (OverlapSolver clamp bug), and those are recorded as hangs.
    //   prelude               file header and the RNG / rounding / nor / shuffle tables
    //   random <seed>         one random-room case with the Demux overlap settings
    //   randomsmall <seed>    one random-room case with Test_LayoutBuilder's small enclosing rect
    //   res64 <seed>          one resolution-64 case
    //   demux <seed>          one Demux world generation case
    public static void main(String[] args) {
        buildCatalog();

        String section = args.length > 0 ? args[0] : "prelude";
        switch (section) {
        case "prelude":
            p("// Generated by tests/golden/generate.sh (GoldenHarness.java) from the original troidgen.");
            p("// Do not edit by hand: regenerate it (see tests/golden/README.md).");
            p("#pragma once");
            p("");
            p("#include \"golden_types.h\"");
            p("");
            p("namespace troidgen_golden {");
            p("");
            emitRandom();
            emitRound();
            emitNor();
            emitShuffle();
            break;
        case "random":
            emitRandomRoomLayout(Long.parseLong(args[1]), false);
            break;
        case "randomsmall":
            emitRandomRoomLayout(Long.parseLong(args[1]), true);
            break;
        case "res64":
            emitResolution64Layout(Long.parseLong(args[1]));
            break;
        case "demux":
            emitDemuxLayout(Long.parseLong(args[1]));
            break;
        default:
            throw new IllegalArgumentException("unknown section " + section);
        }

        System.out.print(out);
    }
}
