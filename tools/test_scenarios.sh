#!/bin/bash
# Cenários que precisam do sistema, não só do programa: sistema de arquivos só de leitura, disco cheio
# e dois monitores. Monta os sistemas de arquivos e roda o autoteste apontando para eles.
# Uso: bash tools/test_scenarios.sh [build/app/quill]
EXE=$(readlink -f "${1:-$(dirname "$0")/../build/app/quill}")
WORK=$(mktemp -d); FALHAS=0

RO="$WORK/somente-leitura"; CHEIO="$WORK/cheio"; mkdir -p "$RO" "$CHEIO"
MONTOU_RO=0; MONTOU_CHEIO=0
if mount -t tmpfs -o size=1M tmpfs "$RO" 2>/dev/null; then
    printf 'um\n' > "$RO/arq.txt"; mount -o remount,ro "$RO" && MONTOU_RO=1
fi
if mount -t tmpfs -o size=1M tmpfs "$CHEIO" 2>/dev/null; then MONTOU_CHEIO=1; fi
[ $MONTOU_RO = 1 ] || echo "[PULADO] sistema só de leitura: não consegui montar tmpfs"
[ $MONTOU_CHEIO = 1 ] || echo "[PULADO] disco cheio: não consegui montar tmpfs"

SAIDA=$(QT_QPA_PLATFORM=offscreen QUILL_HEADLESS=1 \
    QUILL_TEST_RO_FILE=$([ $MONTOU_RO = 1 ] && echo "$RO/arq.txt") \
    QUILL_TEST_FULL_DIR=$([ $MONTOU_CHEIO = 1 ] && echo "$CHEIO") \
    XDG_CONFIG_HOME="$WORK/c/.config" HOME="$WORK/c" \
    timeout 900 "$EXE" --selftest 2>&1)
[ -n "$SAIDA" ] || echo "[FALHOU] autoteste não deu saída (travou?)"
echo "$SAIDA" | grep -E "só de leitura|disco cheio|memória"
echo "$SAIDA" | grep -q "TODOS OS TESTES PASSARAM" || {
    echo "$SAIDA" | grep FALHOU
    echo "[FALHOU] autoteste não terminou (últimas linhas abaixo)"; echo "$SAIDA" | tail -5
    FALHAS=1
}
[ $MONTOU_RO = 1 ] && { mount -o remount,rw "$RO" 2>/dev/null; umount "$RO" 2>/dev/null; }
[ $MONTOU_CHEIO = 1 ] && umount "$CHEIO" 2>/dev/null

# Dois monitores: uma tela do X com duas saídas.
pkill Xvfb 2>/dev/null; sleep 1
Xvfb :98 +xinerama -screen 0 1280x800x24 -screen 1 1024x768x24 >/dev/null 2>&1 &
sleep 3
printf 'dois monitores\n' > "$WORK/m.txt"
DISPLAY=:98 QUILL_SCREENSHOT="$WORK/m.png" QUILL_CONFIG_DIR="$WORK/c3" XDG_CONFIG_HOME="$WORK/c3" HOME="$WORK/c3" \
    timeout 120 "$EXE" -multiInst -nosession "$WORK/m.txt" >/dev/null 2>&1
if [ -s "$WORK/m.png" ]; then echo "[OK] abre numa tela com dois monitores"; else echo "[FALHOU] não abriu com dois monitores"; FALHAS=1; fi
pkill Xvfb 2>/dev/null
exit $FALHAS
