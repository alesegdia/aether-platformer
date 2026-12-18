# Golden data from the original Java troidgen

`../golden_data.h` holds results produced by the **original Java library**
(`demux/game/troidgen`). `troidgen_tests` checks the C++ port against them bit for bit: the
random number sequences, `Math.round` and `(int)` casts, the `Vec2.nor` quirk, `Util.shuffle`,
and whole layouts (room ids, positions and sizes as float bit patterns, every link connection,
the Demux start room, and the next random number after each scenario, so the port must also
draw exactly as many random numbers as the original).

The Java sources are not changed. `GoldenHarness.java` makes them deterministic:

- **Seeding.** `LayoutBuilder.generate()` replaces the global `RNG.rng` with an unseeded
  generator, then calls the validator before using it. Every validator is wrapped in
  `SeedingValidator`, which puts back one shared seeded generator on its first call. A whole
  run is therefore one `java.util.Random` stream, which is what the C++ port does (one
  `troidgen::Random` passed by reference, never reseeded).
- **Hashtable order.** `ExactRoomProvider` keeps a `Hashtable<RoomInfo, Integer>` and
  `RoomInfo` has identity hashing, so the original walks it in a different order every run. The
  harness uses `OrderedRoomInfo`, whose hash makes the table iterate in insertion order, the
  order the C++ `ExactRoomProvider` uses.

## Scenarios

| Table | Harness section | What it runs |
|---|---|---|
| `kRandomCases`, `kRoundCases`, `kNorCases`, `kShuffleCases` | `prelude` | Java primitives |
| `kRandomRoomLayouts` | `random <seed>` | random rooms, three chained `generate()` calls (more than 10, 20, 30 rooms), Demux overlap settings, then `GraphBuilder` + `LinkBuilder` |
| `kSmallEnclosingLayouts` | `randomsmall <seed>` | the same with `Test_LayoutBuilder`'s settings (enclosing 40x30, no size tweak) |
| `kResolution64Layouts` | `res64 <seed>` | one `generate()` at the default resolution 64 |
| `kDemuxLayouts` | `demux <seed>` | Demux world generation: `MultipleConstraintComposer.compose()`, graph, links and the start room pick of `RestartGameScreen` |

Each table has a `...OriginalHangs` list: seeds the original never finishes (it was stopped by a
timeout). For those seeds the port must throw `troidgen::GenerationError` from one of its loop
caps. All `Test_LayoutBuilder` seeds tried so far hang: the `OverlapSolver` clamp bug pushes a
room outside the small enclosing rectangle and the solver loops forever.

`troidgen_tests.cpp` mirrors every scenario in C++; keep both sides in step when changing one.

## Regenerating

Needs a JDK and Git Bash (or any bash with coreutils `timeout`). On Windows point `JAVA` and
`JAVAC` at the JDK binaries: the `java` on `PATH` is usually Oracle's launcher shim, and
`timeout` would kill only the shim and leave the real JVM running.

```sh
JAVA="/c/Program Files/Java/jdk-22/bin/java.exe" \
JAVAC="/c/Program Files/Java/jdk-22/bin/javac.exe" \
CASE_TIMEOUT=15 \
bash libs/troidgen/tests/golden/generate.sh ../demux/game/troidgen/src/main/java
```

The argument is the folder holding `com/alesegdia/troidgen`. Every case runs in its own JVM;
`CASE_TIMEOUT` (seconds, default 20) decides when a case counts as a hang. The seeds of each
table are listed at the end of `generate.sh`.
