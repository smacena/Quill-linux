#!/bin/bash
# Prova que o SDK publicado na release compila um plugin e que o Quill o carrega.
# Faz o que o dono faria: baixa/extrai o pacote do SDK, compila o exemplo com cmake e abre o Quill com ele.
# Uso: bash tools/test_sdk.sh [build/app/quill]
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
EXE=$(readlink -f "${1:-$ROOT/build/app/quill}")
WORK=$(mktemp -d)
sh "$ROOT/sdk/tools/package.sh" >/dev/null
PACOTE=$(ls -t "$ROOT"/dist/quill-sdk-*.tar.gz | head -1)
echo "pacote do SDK: $(basename "$PACOTE")"
tar xzf "$PACOTE" -C "$WORK"
SDK=$(ls -d "$WORK"/quill-sdk-*)
cmake -S "$SDK/examples/hello" -B "$WORK/build" -DCMAKE_BUILD_TYPE=Release -DQUILL_SDK_DIR="$SDK" >/dev/null
cmake --build "$WORK/build" -j"$(nproc)" >/dev/null
SO=$(find "$WORK/build" -name "*.so" | head -1)
test -n "$SO" || { echo "[FALHOU] o exemplo do SDK não gerou nenhum .so"; exit 1; }
echo "plugin compilado: $(basename "$SO")"
mkdir -p "$WORK/plugins" && cp "$SO" "$WORK/plugins/"
cfg="$WORK/cfg"; mkdir -p "$cfg"
MENUS=$(QUILL_PLUGIN_DIR="$WORK/plugins" QUILL_DUMP_MENUS=1 QUILL_HEADLESS=1 QT_QPA_PLATFORM=offscreen \
        XDG_CONFIG_HOME="$cfg" QUILL_CONFIG_DIR="$cfg/q" HOME="$cfg" timeout 120 "$EXE" -multiInst -nosession 2>/dev/null || true)
if echo "$MENUS" | grep -qi "^Plugins/.*Hello"; then
    echo "[OK] o Quill carregou o plugin compilado com o SDK e mostrou o comando dele no menu"
    exit 0
fi
echo "[FALHOU] o plugin do SDK não apareceu no menu Plugins"
echo "$MENUS" | grep -i "^Plugins/" | head -5
exit 1
