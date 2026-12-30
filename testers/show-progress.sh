#!/bin/sh
# Usage: show-progress.sh [options of jcunit]
# The second test prints what jcunit has shown before it.
jcunit="$(pwd)/bin/jcunit"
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

"$jcunit" --no-cache "$@" progress.test > output
cat progress
