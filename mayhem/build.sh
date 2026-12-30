#!/usr/bin/env bash
# Builds nanodbc (single translation unit, sanitized), three libFuzzer harnesses + standalone
# reproducers, and the known-answer oracle (normal flags). Dependencies (unixODBC, the SQLite ODBC
# driver) are apt packages installed in the image, so a re-run needs no network.
set -euo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
: "${SANITIZER_FLAGS=-fsanitize=address,undefined -fno-sanitize-recover=all -fno-omit-frame-pointer}"
: "${DEBUG_FLAGS:=-g -gdwarf-3}"
: "${CC:=clang}" ; : "${CXX:=clang++}" ; : "${LIB_FUZZING_ENGINE:=-fsanitize=fuzzer}"
: "${MAYHEM_JOBS:=$(nproc)}"
: "${COVERAGE_FLAGS=}"
export SANITIZER_FLAGS DEBUG_FLAGS CC CXX LIB_FUZZING_ENGINE MAYHEM_JOBS COVERAGE_FLAGS

cd "$SRC"
B="$SRC/build-fuzz"
T="$SRC/build-tests"
mkdir -p "$B" "$T"
CXXSTD="-std=c++17"

# 1) the project, sanitized, DWARF 3, with SanCov edge instrumentation (fuzzer-no-link) so the fuzzer sees library coverage
COV="-fsanitize=fuzzer-no-link"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS $COV $CXXSTD -I"$SRC" -c nanodbc/nanodbc.cpp -o "$B/nanodbc.o"
$CXX $SANITIZER_FLAGS $DEBUG_FLAGS $CXXSTD -c mayhem/lsan_off.cc -o "$B/lsan_off.o"
$CC $SANITIZER_FLAGS $DEBUG_FLAGS -c "$STANDALONE_FUZZ_MAIN" -o "$B/standalone_main.o"

# 2) harnesses (fuzzer + standalone)
for h in fuzz_execute fuzz_bind fuzz_catalog; do
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $COV $CXXSTD -I"$SRC" -Imayhem -c "mayhem/$h.cpp" -o "$B/$h.o"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS $LIB_FUZZING_ENGINE "$B/$h.o" "$B/nanodbc.o" "$B/lsan_off.o" -lodbc -o "/mayhem/$h"
  $CXX $SANITIZER_FLAGS $DEBUG_FLAGS "$B/$h.o" "$B/standalone_main.o" "$B/nanodbc.o" "$B/lsan_off.o" -lodbc -o "/mayhem/$h-standalone"
done

# 3) the known-answer oracle, NORMAL flags
$CXX -O1 $COVERAGE_FLAGS $CXXSTD -I"$SRC" mayhem/oracle_test.cpp nanodbc/nanodbc.cpp -lodbc -o "$T/oracle_test"
