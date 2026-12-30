#!/usr/bin/env bash
#
# mayhem/test.sh — RUNS the known-answer oracle built by mayhem/build.sh (nanodbc against an in-memory
# SQLite ODBC database) and diffs its output with mayhem/oracle_expected.txt. A no-op program prints
# nothing and fails the diff.
set -uo pipefail
[ -n "${SOURCE_DATE_EPOCH:-}" ] || unset SOURCE_DATE_EPOCH
cd "$SRC"
# emit_ctrf <tool> <passed> <failed> [skipped] [pending] [other]
# Writes a CTRF report (file + stdout `CTRF {...}` marker) and returns non-zero iff failed>0.
emit_ctrf() {
  local tool="$1" passed="$2" failed="$3" skipped="${4:-0}" pending="${5:-0}" other="${6:-0}"
  local tests=$(( passed + failed + skipped + pending + other ))
  cat > "${CTRF_REPORT:-$SRC/ctrf-report.json}" <<JSON
{
  "results": {
    "tool": { "name": "$tool" },
    "summary": {
      "tests": $tests,
      "passed": $passed,
      "failed": $failed,
      "pending": $pending,
      "skipped": $skipped,
      "other": $other
    }
  }
}
JSON
  printf 'CTRF {"results":{"tool":{"name":"%s"},"summary":{"tests":%d,"passed":%d,"failed":%d,"pending":%d,"skipped":%d,"other":%d}}}\n' \
    "$tool" "$tests" "$passed" "$failed" "$pending" "$skipped" "$other"
  [ "$failed" -eq 0 ]
}

RUNNER="$SRC/build-tests/oracle_test"
[ -x "$RUNNER" ] || { echo "missing $RUNNER (build.sh should have built it)" >&2; emit_ctrf "nanodbc-oracle" 0 1 0; exit 1; }

out="$("$RUNNER" 2>&1)"
passed=0; failed=0
while IFS= read -r want; do
  if printf '%s\n' "$out" | grep -qxF -- "$want"; then passed=$((passed+1)); else failed=$((failed+1)); echo "MISSING: $want" >&2; fi
done < mayhem/oracle_expected.txt
if [ "$(printf '%s\n' "$out" | wc -l)" -ne "$(wc -l < mayhem/oracle_expected.txt)" ]; then
  failed=$((failed+1)); echo "unexpected output:" >&2; printf '%s\n' "$out" >&2
fi
emit_ctrf "nanodbc-oracle" "$passed" "$failed" 0
