#!/bin/sh
# Usage: unreadable-files.sh [options of testcalque] paths...
testcalque="$(pwd)/bin/testcalque"
dir=$(mktemp -d) || exit 1
trap 'chmod -R u+rwx "${dir:?}"; rm -rf "${dir:?}"' EXIT
cd "$dir" || exit 1

print_test() {
    printf '@test("%s")\n@whenRun("/bin/echo")\n@expectOutput("stdout")\n\n\n@endtest\n' "$1"
}

mkdir -p tests/closed-dir tests/no-entry-dir
print_test "First test" > tests/a.test
print_test "Unreadable test" > tests/b.test
print_test "Last test" > tests/c.test
print_test "Test in the closed directory" > tests/closed-dir/d.test
print_test "Test without access" > tests/no-entry-dir/e.test
ln -s closed-dir/d.test tests/link.test

chmod 000 tests/b.test tests/closed-dir
chmod 600 tests/no-entry-dir

"$testcalque" --no-cache "$@"
