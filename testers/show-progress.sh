#!/bin/sh
# Usage: show-progress.sh [options of testcalque]
# The second test prints what testcalque has shown before it.
testcalque="$(pwd)/bin/testcalque"
dir=$(mktemp -d) || exit 1
trap 'rm -rf "${dir:?}"' EXIT
cd "$dir" || exit 1

cat > progress.test <<'END'
@test("First test")
@whenRun("/bin/echo")
@expectExitCode("0")
@endtest

@test("Second test")
@whenRun("/bin/cp", args="output progress")
@expectExitCode("0")
@endtest
END

"$testcalque" --no-cache "$@" progress.test > output
cat progress
