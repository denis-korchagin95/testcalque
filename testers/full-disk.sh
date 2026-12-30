#!/bin/sh
# Usage: full-disk.sh paths...
# The limit makes each write to a file fail as if the disk was full, the output must not be a file.
trap '' XFSZ
ulimit -f 0
./bin/testcalque --no-cache "$@"
