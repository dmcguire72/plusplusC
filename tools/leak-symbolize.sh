#!/bin/sh
# ++C Runtime Library
# Licensed under the MIT License

exe=$1
if [ -z "$exe" ] || [ ! -f "$exe" ]; then
    echo "usage: $0 <executable> < report" >&2
    exit 2
fi
dir=$(dirname "$exe")

if command -v llvm-symbolizer >/dev/null 2>&1; then
    sym() { llvm-symbolizer --obj="$1" --functions=linkage --inlining=false --demangle "$2" 2>/dev/null | sed -n '1p;2p' | paste -sd' ' -; }
elif command -v addr2line >/dev/null 2>&1; then
    sym() { addr2line -f -C -e "$1" "$2" 2>/dev/null | paste -sd' ' -; }
else
    echo "$0: need llvm-symbolizer or addr2line" >&2
    exit 2
fi

while IFS= read -r line; do
    printf '%s\n' "$line"
    site=$(printf '%s' "$line" | sed -nE 's/.*\(([^+()]+)\+0x([0-9a-fA-F]+)\).*/\1 \2/p')
    if [ -n "$site" ]; then
        mod=${site% *}
        off=${site#* }
        obj=$exe
        [ "$mod" != "exe" ] && obj=$dir/$mod
        if [ -f "$obj" ]; then
            where=$(sym "$obj" "$(printf '0x%x' $(( 0x$off - 1 )))")
            [ -n "$where" ] && printf 'xxc-leak:       at %s\n' "$where"
        fi
    fi
done
