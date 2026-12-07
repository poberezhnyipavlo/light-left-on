#!/usr/bin/env bash
# Runs every SIL scenario and compares its output with the golden file.
# Usage: scripts/sil.sh
# Exit code: 0 - all scenarios match, 1 - build failed, a scenario differs, or no scenarios found.

set -euo pipefail
shopt -s nullglob

cd "$(dirname "$0")/.."

readonly PROGRAM=".pio/build/sil/program"

pio run -e sil --silent

passed=0
failed=0
scenarios=(scenarios/*.txt)

if (( ${#scenarios[@]} == 0 )); then
    echo "No scenarios found in scenarios/"
    exit 1
fi

for scenario in "${scenarios[@]}"; do
    name="$(basename "${scenario%.txt}")"
    expected="${scenario%.txt}.expected"

    if [[ ! -f "$expected" ]]; then
        echo "FAIL $name (missing $expected)"
        failed=$((failed + 1))
        continue
    fi

    if diff -u "$expected" <("$PROGRAM" "$scenario" 2>&1); then
        echo "OK   $name"
        passed=$((passed + 1))
    else
        echo "FAIL $name"
        failed=$((failed + 1))
    fi
done

echo
echo "$passed passed, $failed failed"

(( failed == 0 ))
