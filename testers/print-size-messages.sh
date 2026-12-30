#!/bin/sh
./bin/testcalque --no-cache "$1" | grep -E '^The .* MiB!$|^Passed: '
