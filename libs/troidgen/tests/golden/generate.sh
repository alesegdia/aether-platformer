#!/usr/bin/env bash
# Regenerates tests/golden_data.h from the ORIGINAL Java troidgen (see README.md).
#
#   tests/golden/generate.sh <java-troidgen-src-dir>
#
# <java-troidgen-src-dir> is the folder holding com/alesegdia/troidgen, for example
# demux/game/troidgen/src/main/java. Needs a JDK (javac, java) and coreutils timeout.
# Works from Git Bash on Windows (paths given to java are converted with cygpath).
#
# Every case runs in its own JVM with a timeout (CASE_TIMEOUT seconds, default 20). A case that
# times out is recorded in the matching *OriginalHangs list: the original never finishes it, so the
# C++ port must stop on one of its loop caps for that seed instead.

set -euo pipefail

SRC_DIR="${1:?usage: generate.sh <java-troidgen-src-dir>}"
HERE="$(cd "$(dirname "$0")" && pwd)"
OUT="$HERE/../golden_data.h"
CASE_TIMEOUT="${CASE_TIMEOUT:-20}"
# Point these at the JDK binaries directly when "java" on PATH is a launcher shim (Oracle's
# javapath on Windows): timeout would kill only the shim and leave the real JVM running.
JAVA="${JAVA:-java}"
JAVAC="${JAVAC:-javac}"

WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

native_path() {
    if command -v cygpath >/dev/null 2>&1; then cygpath -w "$1"; else echo "$1"; fi
}

CLASSES="$(native_path "$WORK/classes")"
find "$SRC_DIR" -name '*.java' > "$WORK/sources.txt"
if command -v cygpath >/dev/null 2>&1; then
    while IFS= read -r f; do cygpath -w "$f"; done < "$WORK/sources.txt" > "$WORK/sources-native.txt"
    mv "$WORK/sources-native.txt" "$WORK/sources.txt"
fi
"$JAVAC" -nowarn -d "$CLASSES" "@$(native_path "$WORK/sources.txt")" 2>&1 | grep -v '^Note:' || true
"$JAVAC" -nowarn -cp "$CLASSES" -d "$CLASSES" "$(native_path "$HERE/GoldenHarness.java")" 2>&1 | grep -v '^Note:' || true

run_case() {
    timeout "$CASE_TIMEOUT" "$JAVA" -cp "$CLASSES" GoldenHarness "$@"
}

# section <array name> <scenario> <cases wanted> <seed>...
# Emits up to <cases wanted> finished cases, plus the seeds that timed out on the way.
section() {
    local name="$1" scenario="$2" wanted="$3"
    shift 3
    local done_cases=0
    local hangs=()
    echo "inline const std::vector<LayoutCase> $name = {"
    for seed in "$@"; do
        local status=0
        local result
        result="$(run_case "$scenario" "$seed")" || status=$?
        if [ "$status" -eq 0 ]; then
            echo "$result"
            done_cases=$((done_cases + 1))
        elif [ "$status" -eq 124 ]; then
            echo "$scenario seed $seed: no result after ${CASE_TIMEOUT}s, recorded as a hang" >&2
            hangs+=("${seed}LL")
        else
            echo "$scenario seed $seed failed with status $status" >&2
            exit 1
        fi
        if [ "$done_cases" -ge "$wanted" ]; then break; fi
    done
    echo "};"
    echo ""
    local joined=""
    if [ "${#hangs[@]}" -gt 0 ]; then joined="$(printf '%s, ' "${hangs[@]}")"; fi
    echo "inline const std::vector<int64_t> ${name}OriginalHangs = { ${joined}};"
    echo ""
}

{
    run_case prelude
    section kRandomRoomLayouts random 3 1 2 3 4 5 6 7 8 9 10
    section kSmallEnclosingLayouts randomsmall 99 1 2 3
    section kResolution64Layouts res64 2 5 6 7 8 9 10
    section kDemuxLayouts demux 5 1 2 3 4 5 6 7 8 9 10 12345 20260101
    echo "}"
} > "$OUT.tmp"
mv "$OUT.tmp" "$OUT"
echo "wrote $OUT" >&2
