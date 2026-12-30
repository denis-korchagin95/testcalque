#!/bin/sh
# Usage: stop-with-given-file.sh <arguments of @given>
testcalque="$(pwd)/bin/testcalque"
dir=$(mktemp -d) || exit 1
trap 'rm -rf "${dir:?}"' EXIT
cd "$dir" || exit 1

cat > hang.sh <<'END'
#!/bin/sh
echo "$1" > path.tmp
mv path.tmp path
sleep 20
END
chmod +x hang.sh
printf '@test("A stopped test")\n@given(%s)\nsome text\n@whenRun("./hang.sh")\n@expectOutput("stdout")\n@endtest\n' "$1" > stopped.test

"$testcalque" --no-cache stopped.test > /dev/null &
pid=$!
while [ ! -f path ] && kill -0 "$pid"; do
    sleep 0.1
done
path=$(cat path)
[ -f "$path" ] && echo "the file exists while the program runs"

kill -TERM "$pid"
wait "$pid"

[ -e "$path" ] || echo "the file is removed"
parent=$(dirname "$path")
[ "$parent" = /tmp ] || [ -e "$parent" ] || echo "the directory is removed"
