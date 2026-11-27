#!/bin/sh
# Instala o Quill para o usuário atual (sem root) em ~/.local, ou no prefixo dado: install-user.sh [prefixo]
# Precisa do build feito em build/. Para instalar no sistema todo: sudo sh packaging/install-user.sh /usr/local
set -eu
ROOT=$(cd "$(dirname "$0")/.." && pwd)
PREFIX="${1:-$HOME/.local}"
cmake --install "$ROOT/build" --prefix "$PREFIX"
command -v update-desktop-database >/dev/null 2>&1 && update-desktop-database "$PREFIX/share/applications" 2>/dev/null || true
command -v gtk-update-icon-cache >/dev/null 2>&1 && gtk-update-icon-cache -q "$PREFIX/share/icons/hicolor" 2>/dev/null || true
echo "Quill instalado em $PREFIX (executável: $PREFIX/bin/quill)"
