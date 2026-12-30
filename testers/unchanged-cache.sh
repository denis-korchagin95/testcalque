#!/bin/sh
testcalque="$(pwd)/bin/testcalque"
fixtures="$(pwd)/tests/fixtures"
dir=$(mktemp -d) || exit 1
trap 'rm -rf "${dir:?}"' EXIT
cd "$dir" || exit 1
unset TESTCALQUE_NO_CACHE

run_again() {
    touch -t 202601010000 .testcalque_cache
    touch -t 202601010001 reference
    "$testcalque" "$2" > /dev/null
    if [ -n "$(find .testcalque_cache -newer reference)" ]; then
        echo "$1: written"
    else
        echo "$1: not written"
    fi
}

"$testcalque" "$fixtures/empty-stdin-inner.test" > /dev/null
run_again "the same file" "$fixtures/empty-stdin-inner.test"
run_again "another file" "$fixtures/reference-inner.test"
