#!/bin/sh
testcalque="$(pwd)/bin/testcalque"
dir=$(mktemp -d) || exit 1
trap 'rm -rf "${dir:?}"' EXIT
cd "$dir" || exit 1
unset TESTCALQUE_NO_CACHE

run() {
    "$testcalque" --no-summary --run-mode=detail suite.test 2>&1
    echo "exit code $?"
}

cat > suite.test <<'END'
@test("Some test")
@whenRun("/bin/echo", args="some text")
@expectOutput("stdout")
some text

@endtest
END

expected=$(run)
cp .testcalque_cache cache
size=$(($(wc -c < cache)))
offset=0
failures=0

# the bytes look like a huge length
while [ "$offset" -lt "$size" ]; do
    cp cache .testcalque_cache
    printf '\360\377\377\377' | dd of=.testcalque_cache bs=1 seek="$offset" conv=notrunc 2> /dev/null
    [ "$(run)" = "$expected" ] || failures=$((failures + 1))
    offset=$((offset + 1))
done

echo "$expected"
echo "failures: $failures"
