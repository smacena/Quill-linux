#!/bin/bash
# Teste de queda: digita um texto sem salvar, mata o Quill com kill -9 e confere que o texto volta ao abrir de novo.
# Precisa de: xvfb openbox xdotool at-spi2-core dbus-x11 python3-pyatspi. Uso: bash tools/test_crash_recovery.sh [build/app/quill]
EXE=$(readlink -f "${1:-$(dirname "$0")/../build/app/quill}")
PY=$(command -v python3.12 || command -v python3)
CFG=$(mktemp -d)
pkill Xvfb; pkill -x quill; pkill openbox
export DISPLAY=:99 QT_ACCESSIBILITY=1
Xvfb :99 -screen 0 1280x800x24 >/dev/null 2>&1 &
sleep 2
cat > "$CFG/inner.sh" <<'EOS'
/usr/libexec/at-spi-bus-launcher --launch-immediately >/dev/null 2>&1 &
sleep 2
openbox >/dev/null 2>&1 &
sleep 1
start() { env QUILL_CONFIG_DIR="$CFG" XDG_CONFIG_HOME="$CFG" HOME="$CFG" "$EXE" -multiInst >/dev/null 2>&1 &
  for i in $(seq 1 30); do xdotool search --onlyvisible --class quill >/dev/null 2>&1 && break; sleep 1; done; sleep 4; }
start
xdotool windowfocus "$(xdotool search --onlyvisible --class quill | head -1)"; sleep 1
xdotool type "texto importante nao salvo 12345"; sleep 15
pkill -9 -x quill; sleep 2
start
$PY - > "$CFG/result.txt" <<'EOP'
import pyatspi
d=pyatspi.Registry.getDesktop(0)
def find(a):
    if a.getRoleName()=="text": return a
    for i in range(a.childCount):
        try: r=find(a.getChildAtIndex(i))
        except Exception: r=None
        if r: return r
for i in range(d.childCount):
    app=d.getChildAtIndex(i)
    if app and app.name=="quill":
        t=find(app); print("TEXTO:"+t.queryText().getText(0,-1))
        tabs=[]
        def walk(a):
            if a.getRoleName()=="page tab": tabs.append(a.name)
            for j in range(a.childCount):
                try: walk(a.getChildAtIndex(j))
                except Exception: pass
        walk(app); print("ABAS:",len(tabs))
EOP
pkill -x quill
EOS
EXE="$EXE" CFG="$CFG" PY="$PY" dbus-run-session -- bash "$CFG/inner.sh" >/dev/null 2>&1
cat "$CFG/result.txt"
pkill Xvfb; pkill openbox
if grep -q "TEXTO:texto importante nao salvo 12345" "$CFG/result.txt" && grep -q "ABAS: 1" "$CFG/result.txt"; then echo "[OK] o texto não salvo voltou depois da queda, em uma só aba"; exit 0; fi
echo "[FALHOU] o texto não voltou depois da queda"; exit 1
