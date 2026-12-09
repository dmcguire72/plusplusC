#!/bin/sh
# ++C Runtime Library
# Licensed under the MIT License
set -e

EFI=${1:-out/BOOTX64.EFI}
IMG=${2:-out/disk.iso}
SIZE=${SIZE_MB:-64}
BOOT_NAME=${BOOT_NAME:-BOOTX64.EFI}
WORK="$(dirname "$IMG")/iso-root"
ESP="$WORK/boot/efiboot.img"

if [ ! -f "$EFI" ]; then
    echo "EFI executable not found: $EFI" >&2
    exit 1
fi

mkdir -p "$WORK/boot"
rm -f "$ESP" "$IMG"

dd if=/dev/zero of="$ESP" bs=1M count="$SIZE" status=none
mformat -i "$ESP" -F -v EFI ::

mmd -i "$ESP" ::/EFI
mmd -i "$ESP" ::/EFI/BOOT

mcopy -i "$ESP" "$EFI" ::/EFI/BOOT/"$BOOT_NAME"

fat_mkdirs() {
    path=$1
    current=

    oldifs=$IFS
    IFS=/
    set -- $path
    IFS=$oldifs

    for part do
        [ -n "$part" ] || continue
        current=${current:+$current/}$part
        mmd -i "$ESP" "::/$current" 2>/dev/null || :
    done
}

if [ -n "$EXTRA" ]; then
    for item in $EXTRA; do
        SRC="${item%%:*}"
        DST="${item##*:}"
        DST="${DST#/}"

        if [ -f "$SRC" ]; then
            echo "copying $SRC -> ::/$DST"

            DIR=$(dirname "$DST")
            if [ "$DIR" != "." ]; then
                fat_mkdirs "$DIR"
            fi

            mcopy -i "$ESP" "$SRC" "::/$DST"
        fi
    done
fi

xorriso -as mkisofs \
    -R \
    -J \
    -V "LIBXXC_UEFI_MEDIA" \
    -o "$IMG" \
    -eltorito-alt-boot \
    -e boot/efiboot.img \
    -no-emul-boot \
    -isohybrid-gpt-basdat \
    "$WORK"

echo "wrote $IMG (${SIZE}MB EFI partition)"
