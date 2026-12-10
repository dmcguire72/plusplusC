#!/usr/bin/env bash

# the dicks at ubuntu have fucked my life again
# i wish everyone a happy long life, except the
# person who made me write this script

set -Eeuo pipefail

PACKAGE="ovmf-ia32"
SUITE="noble-security"
BASE_URL="https://archive.ubuntu.com/ubuntu"
KEYRING="/usr/share/keyrings/ubuntu-archive-keyring.gpg"
INDEX_PATH="universe/binary-amd64/Packages.xz"

die() {
    echo "ERROR: $*" >&2
    exit 1
}

for cmd in curl gpgv python3 xz sha256sum dpkg-deb apt-get; do
    command -v "$cmd" >/dev/null 2>&1 ||
        die "Required system utility missing: $cmd"
done

[[ $EUID -eq 0 ]] || die "Run with sudo."
[[ -f "$KEYRING" ]] || die "Ubuntu archive keyring not found."

TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "[1/6] Downloading signed Ubuntu repository metadata..."

curl -fLsS \
    "$BASE_URL/dists/$SUITE/InRelease" \
    -o "$TMP/InRelease"

echo "[2/6] Verifying Ubuntu archive signature..."

gpgv \
    --keyring "$KEYRING" \
    --output "$TMP/Release" \
    "$TMP/InRelease" ||
    die "Ubuntu repository signature verification failed."

echo "[3/6] Downloading package index..."

INDEX_HASH="$(
python3 - "$TMP/Release" "$INDEX_PATH" <<'PY'
import sys

release, target = sys.argv[1:]

with open(release) as f:
    lines = f.readlines()

inside = False

for line in lines:
    if line.startswith("SHA256:"):
        inside = True
        continue

    if inside:
        if not line.startswith(" "):
            break

        parts = line.split()
        if len(parts) == 3 and parts[2] == target:
            print(parts[0])
            sys.exit(0)

sys.exit("Package index missing from signed Release metadata")
PY
)" || die "Could not obtain signed package index checksum."

curl -fLsS \
    "$BASE_URL/dists/$SUITE/$INDEX_PATH" \
    -o "$TMP/Packages.xz"

echo "$INDEX_HASH  $TMP/Packages.xz" | sha256sum -c - ||
    die "Package index checksum verification failed."

echo "[4/6] Finding package and validating its metadata..."

xz -dc "$TMP/Packages.xz" > "$TMP/Packages"

read -r VERSION FILENAME PACKAGE_HASH PACKAGE_SIZE DEPENDS PREDEPENDS < <(
python3 - "$TMP/Packages" "$PACKAGE" <<'PY'
import sys

index, wanted = sys.argv[1:]

with open(index) as f:
    for stanza in f.read().split("\n\n"):
        fields = {}

        for line in stanza.splitlines():
            if line.startswith((" ", "\t")):
                continue
            if ": " in line:
                key, value = line.split(": ", 1)
                fields[key] = value

        if fields.get("Package") == wanted:
            if fields.get("Architecture") != "all":
                sys.exit("Unexpected package architecture")

            filename = fields.get("Filename", "")
            if not filename.startswith("pool/") or ".." in filename:
                sys.exit("Invalid package filename")

            print(
                fields.get("Version", ""),
                filename,
                fields.get("SHA256", ""),
                fields.get("Size", ""),
                fields.get("Depends", ""),
                fields.get("Pre-Depends", ""),
                sep="\t"
            )
            sys.exit(0)

sys.exit("Package not found in signed repository index")
PY
) || die "Could not locate package metadata."

[[ -n "$VERSION" && -n "$PACKAGE_HASH" && -n "$PACKAGE_SIZE" ]] ||
    die "Incomplete package metadata."

[[ -z "$DEPENDS" && -z "$PREDEPENDS" ]] ||
    die "Package has dependencies. Refusing to install additional packages."

echo "[5/6] Downloading and verifying package..."

DEB="$TMP/ovmf-ia32.deb"

curl -fLsS \
    "$BASE_URL/$FILENAME" \
    -o "$DEB"

ACTUAL_SIZE="$(stat -c '%s' "$DEB")"

[[ "$ACTUAL_SIZE" == "$PACKAGE_SIZE" ]] ||
    die "Downloaded package size does not match signed metadata."

echo "$PACKAGE_HASH  $DEB" | sha256sum -c - ||
    die "Package SHA256 verification failed."

[[ "$(dpkg-deb -f "$DEB" Package)" == "$PACKAGE" ]] ||
    die "Unexpected package identity."

[[ "$(dpkg-deb -f "$DEB" Version)" == "$VERSION" ]] ||
    die "Package version mismatch."

[[ "$(dpkg-deb -f "$DEB" Architecture)" == "all" ]] ||
    die "Unexpected package architecture."

echo "[6/6] Installing package..."

chmod 755 "$TMP"
chmod 644 "$DEB"


apt-get install \
    -y \
    --no-install-recommends \
    --no-upgrade \
    --no-remove \
    "$DEB"

echo
echo "Successfully installed $PACKAGE ($VERSION)."

