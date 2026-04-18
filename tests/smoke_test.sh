#!/usr/bin/env bash
# End-to-end smoke test: run the binary non-interactively for every preset
# and every colormap, making sure nothing crashes and output is produced.
set -euo pipefail

BIN="${BIN:-build/turing-terminal}"

if [[ ! -x "$BIN" ]]; then
    echo "error: $BIN not found — run 'make' first" >&2
    exit 1
fi

pass=0
fail=0

run_case() {
    local name="$1"; shift
    local tmp
    tmp="$(mktemp)"
    # Redirect stdin from /dev/null so the binary treats itself as non-interactive.
    if "$BIN" --ticks 5 --width 40 --height 10 "$@" </dev/null >"$tmp" 2>&1; then
        if [[ -s "$tmp" ]]; then
            echo "  pass  $name"
            pass=$((pass + 1))
        else
            echo "  FAIL  $name (no output)"
            fail=$((fail + 1))
        fi
    else
        echo "  FAIL  $name (non-zero exit)"
        cat "$tmp" | head -20 | sed 's/^/    /'
        fail=$((fail + 1))
    fi
    rm -f "$tmp"
}

echo "turing-terminal smoke tests"
echo

echo "help output:"
if "$BIN" --help </dev/null | grep -q "turing-terminal"; then
    echo "  pass  --help prints banner"
    pass=$((pass + 1))
else
    echo "  FAIL  --help did not print banner"
    fail=$((fail + 1))
fi

echo
echo "preset × colormap matrix (5 ticks each):"
for preset in spots stripes mazes solitons coral worms; do
    for cmap in turbo viridis inferno grayscale; do
        run_case "$preset/$cmap" --preset "$preset" --colormap "$cmap"
    done
done

echo
echo "no-color mode:"
run_case "no-color ASCII" --no-color --preset spots

echo
echo "unknown preset is rejected:"
if "$BIN" --ticks 1 --preset thisDoesNotExist </dev/null >/dev/null 2>&1; then
    echo "  FAIL  unknown preset should have failed"
    fail=$((fail + 1))
else
    echo "  pass  unknown preset rejected"
    pass=$((pass + 1))
fi

echo
echo "deterministic seed:"
out1="$("$BIN" --ticks 3 --width 30 --height 8 --seed 42 --no-alt-screen </dev/null | md5 -q 2>/dev/null || "$BIN" --ticks 3 --width 30 --height 8 --seed 42 --no-alt-screen </dev/null | md5sum | awk '{print $1}')"
out2="$("$BIN" --ticks 3 --width 30 --height 8 --seed 42 --no-alt-screen </dev/null | md5 -q 2>/dev/null || "$BIN" --ticks 3 --width 30 --height 8 --seed 42 --no-alt-screen </dev/null | md5sum | awk '{print $1}')"
if [[ "$out1" == "$out2" && -n "$out1" ]]; then
    echo "  pass  same seed -> same output ($out1)"
    pass=$((pass + 1))
else
    echo "  FAIL  non-deterministic output ('$out1' vs '$out2')"
    fail=$((fail + 1))
fi

echo
echo "$pass passed, $fail failed"
if (( fail > 0 )); then exit 1; fi
