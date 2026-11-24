#!/bin/sh
# Empacota o SDK do Quill para Linux em dist/quill-sdk-<versão>.tar.gz.
# Uso: sh sdk/tools/package.sh
set -eu

SDK=$(cd "$(dirname "$0")/.." && pwd)
REPO=$(cd "$SDK/.." && pwd)
VERSION=$(sed -n 's/^#define QUILL_SDK_VERSION_STRING "\(.*\)"/\1/p' "$SDK/include/QuillSdkVersion.h")
NAME="quill-sdk-$VERSION"

python3 "$SDK/tools/make_docs.py"

STAGE=$(mktemp -d)
trap 'rm -rf "$STAGE"' EXIT
DEST="$STAGE/$NAME"
mkdir -p "$DEST"
cp -r "$SDK/include" "$SDK/examples" "$SDK/docs" "$SDK/licenses" "$SDK/README.md" "$DEST/"

mkdir -p "$REPO/dist"
tar -C "$STAGE" -czf "$REPO/dist/$NAME.tar.gz" "$NAME"
echo "$REPO/dist/$NAME.tar.gz"
