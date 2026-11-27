#!/bin/sh
# Gera o AppImage do Quill. Baixa e roda o linuxdeploy (binário de terceiros), com autorização do dono do projeto (executado em 27/11/2026).
# Rode na raiz do repositório, com o build já feito em build/.
# Precisa de: cmake, curl e qmake6 (qt6-base-dev-tools). O AppImage deve ser gerado no Ubuntu 22.04.
set -eu

ROOT=$(cd "$(dirname "$0")/../.." && pwd)
WORK="$ROOT/build/appimage"
APPDIR="$WORK/AppDir"
TOOLS="$WORK/tools"
OUT="${1:-$ROOT/dist}"

rm -rf "$APPDIR"
mkdir -p "$APPDIR" "$TOOLS" "$OUT"

# 1. Instala o Quill (programa, temas, APIs, langs.model.xml e plugins) dentro do AppDir.
cmake --install "$ROOT/build" --prefix "$APPDIR/usr"

# 2. Ferramentas de empacotamento (baixadas uma vez).
fetch() {
    [ -x "$TOOLS/$2" ] || { curl -fsSL -o "$TOOLS/$2" "$1" && chmod +x "$TOOLS/$2"; }
}
fetch https://github.com/linuxdeploy/linuxdeploy/releases/download/continuous/linuxdeploy-x86_64.AppImage linuxdeploy
fetch https://github.com/linuxdeploy/linuxdeploy-plugin-qt/releases/download/continuous/linuxdeploy-plugin-qt-x86_64.AppImage linuxdeploy-plugin-qt

# 3. Junta as bibliotecas (Qt e demais) e gera o AppImage. APPIMAGE_EXTRACT_AND_RUN dispensa o FUSE.
export APPIMAGE_EXTRACT_AND_RUN=1
export QMAKE="${QMAKE:-$(command -v qmake6 || command -v qmake)}"
export PATH="$TOOLS:$PATH"
export EXTRA_PLATFORM_PLUGINS="libqoffscreen.so"  # permite testar sem tela (QT_QPA_PLATFORM=offscreen)
export LINUXDEPLOY_OUTPUT_VERSION="${QUILL_VERSION:-0.1.2}"
cd "$WORK"
"$TOOLS/linuxdeploy" --appdir "$APPDIR" --plugin qt \
    --executable "$APPDIR/usr/bin/quill" \
    --desktop-file "$ROOT/packaging/quill.desktop" \
    --icon-file "$ROOT/packaging/icons/hicolor/256x256/apps/quill.png" \
    --output appimage

for f in "$WORK"/Quill*.AppImage; do [ -f "$f" ] && mv "$f" "$OUT/"; done
ls -l "$OUT"/*.AppImage
