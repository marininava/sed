#!/bin/bash

set -eu

PROGRAM="./sed_simplified"
TEMP_DIR=$(mktemp -d)
PASSED=0

trap 'rm -rf "$TEMP_DIR"' EXIT

run_test()
{
    name=$1
    content=$2
    expected=$3
    shift 3

    file="$TEMP_DIR/input.txt"
    expected_file="$TEMP_DIR/expected.txt"

    printf '%s' "$content" > "$file"
    printf '%s' "$expected" > "$expected_file"

    "$PROGRAM" "$file" "$@"

    if ! cmp -s "$file" "$expected_file"; then
        echo "[FAIL] $name"
        exit 1
    fi

    echo "[OK] $name"
    PASSED=$((PASSED + 1))
}

run_error_test()
{
    name=$1
    content=$2
    shift 2

    file="$TEMP_DIR/input.txt"

    printf '%s' "$content" > "$file"
    cp "$file" "$TEMP_DIR/original.txt"

    if "$PROGRAM" "$file" "$@" 2>/dev/null; then
        echo "[FAIL] $name: expected an error"
        exit 1
    fi

    if ! cmp -s "$file" "$TEMP_DIR/original.txt"; then
        echo "[FAIL] $name: original file changed"
        exit 1
    fi

    echo "[OK] $name"
    PASSED=$((PASSED + 1))
}

run_test "Prefix" $'Hello!\nSecond line.\n' \
    $'Test: Hello!\nTest: Second line.\n' -p "Test: "

run_test "Suffix" $'Hello!\nSecond line.\n' \
    $'Hello! END\nSecond line. END\n' -s " END"

run_test "Replacement" $'Hello!\nHello again!\n' \
    $'Hi!\nHi again!\n' -r "Hello" "Hi"

run_test "Deletion" $'Hello!\nThis is a test.\nThird line.\n' \
    $'Hello!\nThird line.\n' -d "test"

run_test "No matches" $'Hello!\nSecond line.\n' \
    $'Hello!\nSecond line.\n' -r "Python" "C"

run_test "Empty replacement" $'Hello!\nHello again!\n' \
    $'!\n again!\n' -r "Hello" ""

run_test "Empty lines" $'First\n\nThird\n' \
    $'XFirst\nX\nXThird\n' -p "X"

run_test "Final line without newline" \
    "First
Last" "First!
Last!" -s "!"

run_test "Empty file" "" "" -p "X"

run_error_test "Empty replacement pattern preserves file" \
    $'Hello!\n' -r "" "New"

run_error_test "Empty deletion pattern preserves file" \
    $'Hello!\n' -d ""

echo
echo "All $PASSED tests passed!"