#!/bin/bash
# Teste do Quill com o leitor de tela Orca de verdade (AT-SPI), em tela virtual, sem som.
# Precisa de: xvfb openbox xdotool orca speech-dispatcher espeak-ng at-spi2-core dbus-x11 python3-pyatspi.
# Grava ~/.asoundrc e ~/.config/speech-dispatcher/speechd.conf (som nulo e registro das falas) se não existirem.
# Uso: bash tools/test_screen_reader.sh [build/app/quill]
# Confere que o Orca fala a janela, a linha do editor, os itens de menu, o movimento do cursor e a seleção.
EXE=$(readlink -f "${1:-$(dirname "$0")/../build/app/quill}")
PY=$(command -v python3.12 || command -v python3)   # o python3 do sistema, com o módulo gi
LOGDIR=/tmp/quill-speechd-logs
mkdir -p "$LOGDIR" "$HOME/.config/speech-dispatcher"
[ -f "$HOME/.asoundrc" ] || printf 'pcm.!default { type null }\nctl.!default { type null }\n' > "$HOME/.asoundrc"
cat > "$HOME/.config/speech-dispatcher/speechd.conf" <<EOF
AddModule "espeak-ng" "sd_espeak-ng" "espeak-ng.conf"
DefaultModule espeak-ng
AudioOutputMethod "alsa"
LogLevel 5
LogDir "$LOGDIR"
EOF
rm -f "$LOGDIR"/*
pkill -f speech-dispatch; pkill -f sd_; pkill Xvfb; pkill -x quill; pkill -f bin/orca; pkill openbox
rm -rf /tmp/runtime-root/speech-dispatcher
export DISPLAY=:99 QT_ACCESSIBILITY=1
Xvfb :99 -screen 0 1280x800x24 >/dev/null 2>&1 &
sleep 2
cat > /tmp/quill-sr-inner.sh <<'EOS'
/usr/libexec/at-spi-bus-launcher --launch-immediately >/dev/null 2>&1 &
sleep 2
openbox >/dev/null 2>&1 &
sleep 2
printf 'primeira linha\nsegunda linha\nterceira linha\n' > /tmp/quill-sr-amostra.txt
mkdir -p /tmp/quill-sr-cfg
QUILL_CONFIG_DIR=/tmp/quill-sr-cfg XDG_CONFIG_HOME=/tmp/quill-sr-cfg HOME=/tmp/quill-sr-cfg "$EXE" -multiInst -nosession /tmp/quill-sr-amostra.txt >/dev/null 2>&1 &
sleep 4
$PY "$(command -v orca)" --replace >/dev/null 2>&1 &
sleep 12
WID=$(xdotool search --onlyvisible --class quill | head -1)
xdotool windowfocus "$WID"; sleep 1
xdotool key alt+f; sleep 2; xdotool key Down; sleep 2; xdotool key Down; sleep 2; xdotool key Escape; sleep 2; xdotool key Escape; sleep 2
xdotool key Down; sleep 2; xdotool key Down; sleep 2
xdotool key ctrl+Home; sleep 2
xdotool key shift+Right; sleep 2
pkill -x quill; sleep 1
EOS
EXE="$EXE" PY="$PY" dbus-run-session -- bash /tmp/quill-sr-inner.sh >/dev/null 2>&1
SPOKEN=$(grep "17:DATA" "$LOGDIR/speech-dispatcher.log" | grep "<speak>" | sed 's/.*17:DATA:|//; s/<mark name="[^"]*"\/>//g; s/<[^>]*>//g')
echo "$SPOKEN"
FAIL=0
for esperado in "Screen reader on" "Quill frame" "primeira linha" "segunda linha" "terceira linha" "New" "Open..." "selected"; do
    if echo "$SPOKEN" | grep -q "$esperado"; then echo "[OK] o Orca falou: $esperado"; else echo "[FALHOU] o Orca não falou: $esperado"; FAIL=1; fi
done
pkill -f speech-dispatch; pkill Xvfb; pkill openbox
exit $FAIL
