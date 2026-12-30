#!/bin/sh
file=$(mktemp /tmp/testcalque_user_file_XXXXXX) || exit 1
suite=$(mktemp) || exit 1
trap 'rm -f "$file" "$suite"' EXIT

printf 'user content' > "$file"
printf '@test("test")\n@given("file", filename="%s")\ntest content\n@whenRun("/bin/cat")\n@expectOutput("stdout")\ntest content\n@endtest\n' "$(basename "$file")" > "$suite"

./bin/testcalque --no-cache "$suite" | tail -n 1
cat "$file"
