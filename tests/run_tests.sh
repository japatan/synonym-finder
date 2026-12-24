#!/bin/bash
# Tests for uqsynonym. Run with "make test".
# To test another build: PROG=/path/to/uqsynonym bash tests/run_tests.sh

cd "$(dirname "$0")/.." || exit 1
prog=$(realpath "${PROG:-./uqsynonym}")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
passed=0
failed=0

# check NAME EXPECTED_STATUS EXPECTED_STDOUT EXPECTED_STDERR ARGUMENT...
# Input comes from $work/input if that file exists.
check() {
    local name="$1" status="$2" out="$3" err="$4" input=/dev/null actual
    shift 4
    [ -f "$work/input" ] && input="$work/input"
    timeout 20 "$prog" "$@" <"$input" >"$work/out" 2>"$work/err"
    actual=$?
    if [ "$actual" -eq "$status" ] && [ "$(cat "$work/out")" = "$out" ] &&
            [ "$(cat "$work/err")" = "$err" ]; then
        passed=$((passed + 1))
    else
        failed=$((failed + 1))
        echo "FAIL: $name (exit $actual, expected $status)"
        sed 's/^/  out: /' "$work/out"
        sed 's/^/  err: /' "$work/err"
    fi
    rm -f "$work/input"
}

usage='Usage: uqsynonym [--thesaurus filename] [--sort] [clue|query ...]'
list="$work/list"
printf 'warm,Hot,toasty,balmy,heated\ncold,icy,frosty\nHOT,balmy,spicy\n' >"$list"

check "plain word" 0 '##### Synonyms of word "cold":
icy
frosty' '' --thesaurus "$list" cold
check "all lines, any case, list order" 0 '##### Synonyms of word "hot":
warm
toasty
balmy
heated
balmy
spicy' '' --thesaurus "$list" hot
check "sorted without duplicates" 0 '##### Synonyms of word "hot":
balmy
heated
spicy
toasty
warm' '' --sort --thesaurus "$list" hot
check "length filter" 0 '##### Synonyms of word "hot" (length 5):
balmy
spicy' '' --sort --thesaurus "$list" 'hot#5'
check "pattern filter" 0 '##### Synonyms of word "warm" (matching pattern "...t.."):
heated' '' --thesaurus "$list" 'warm/...t..'
check "no match" 16 '##### Synonyms of word "zebra": None found' '' \
    --thesaurus "$list" zebra

for value in '+5' ' 5' '-5' 05 2 14 5x '' 99999999999999999999 '5/a..'; do
    check "invalid length [$value]" 20 '' \
        "Query \"hot#$value\" is invalid. Lengths must be integers between 3 and 13." \
        --thesaurus "$list" "hot#$value"
done
for pattern in abc .. '' ..............; do
    check "invalid pattern [$pattern]" 20 '' \
        "Query \"hot/$pattern\" is not valid. Patterns must contain at least one wildcard and between 3 and 13 letters/wildcards" \
        --thesaurus "$list" "hot/$pattern"
done
check "invalid clue" 20 '' \
    'Clue "h0t" not valid. Clues must contain only letters (and at least one letter).' \
    --thesaurus "$list" h0t

check "highest exit status wins" 20 '##### Synonyms of word "zebra": None found
##### Synonyms of word "cold":
icy
frosty' 'Clue "x1" not valid. Clues must contain only letters (and at least one letter).' \
    --thesaurus "$list" x1 zebra cold

check "option repeated" 2 '' "$usage" --sort --sort
check "file name missing" 2 '' "$usage" --thesaurus
check "empty argument" 2 '' "$usage" hot ''
check "unknown option" 2 '' "$usage" --help

check "missing file" 10 '' \
    "uqsynonym: can't read from file \"$work/none\"" --thesaurus "$work/none" hot
check "directory instead of a file" 10 '' \
    "uqsynonym: can't read from file \"$work\"" --thesaurus "$work" hot
number=0
for line in 'one,,two' 'one' '' 'one,two,ONE' 'one,tw0' 'one,two,'; do
    number=$((number + 1))
    printf 'warm,hot\ncold,icy\n%s\n' "$line" >"$work/bad"
    check "invalid list line [$line]" 12 '' \
        "$work/bad:3 invalid line found in thesaurus file" \
        --thesaurus "$work/bad" hot
done

printf 'cold\nzebra' >"$work/input"
check "expressions typed by the user" 16 'Welcome to uqsynonym
Enter query or clue: ##### Synonyms of word "cold":
icy
frosty
Enter query or clue: ##### Synonyms of word "zebra": None found
Enter query or clue: ' '' --thesaurus "$list"
check "sample list" 0 '##### Synonyms of word "small" (length 4):
tiny' '' 'small#4'

echo "uqsynonym: $passed passed, $failed failed"
[ "$failed" -eq 0 ]
