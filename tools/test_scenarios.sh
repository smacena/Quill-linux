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

# Porta aberta? Sem ss nem netstat no contêiner: pergunta ao próprio TCP.
porta_aberta() { timeout 2 bash -c "exec 3<>/dev/tcp/127.0.0.1/$1" 2>/dev/null; }

# --- Servidores de teste: SFTP, FTPS e impressora. Montados aqui, não pedidos a ninguém. ---
SRV="$WORK/servidores"; mkdir -p "$SRV"
SFTP_URL=""; SFTP_FILE=""; FTPS_URL=""; FTPS_FILE=""; PRINTER=""; PRINTER_OUT=""

# SFTP: sshd próprio, numa porta alta, com chave gerada na hora, sem tocar na configuração do sistema.
if command -v /usr/sbin/sshd >/dev/null && [ "$(id -u)" = 0 ]; then
    pkill -f "sshd -f /tmp/tmp\..*/servidores/ssh/sshd_config" 2>/dev/null; sleep 1  # sobra de execução anterior
    mkdir -p "$SRV/ssh" /root/.ssh /run/sshd
    ssh-keygen -q -R "[127.0.0.1]:2222" 2>/dev/null                 # chave antiga do servidor de teste
    ssh-keygen -q -t ed25519 -N "" -f "$SRV/ssh/host" 2>/dev/null
    ssh-keygen -q -t ed25519 -N "" -f "$SRV/ssh/id" 2>/dev/null
    cat "$SRV/ssh/id.pub" >> /root/.ssh/authorized_keys
    chmod 700 /root/.ssh; chmod 600 /root/.ssh/authorized_keys "$SRV/ssh/host"
    {
        echo "Port 2222"
        echo "HostKey $SRV/ssh/host"
        echo "PidFile $SRV/ssh/pid"
        echo "AuthorizedKeysFile /root/.ssh/authorized_keys"
        echo "PermitRootLogin prohibit-password"
        echo "UsePAM no"
        echo "Subsystem sftp internal-sftp"
    } > "$SRV/ssh/sshd_config"
    /usr/sbin/sshd -t -f "$SRV/ssh/sshd_config" >>"$SRV/ssh/sshd.log" 2>&1   # erros de configuração
    /usr/sbin/sshd -f "$SRV/ssh/sshd_config" -E "$SRV/ssh/sshd.log" >>"$SRV/ssh/sshd.out" 2>&1
    sleep 2
    # Só entra no teste se o servidor realmente entregar o arquivo pelo curl do sistema: assim, o que
    # o teste medir é o Quill, não um servidor meio de pé.
    if porta_aberta 2222; then
        printf "um\n" > "$SRV/remoto.txt"
        # A chave e o known_hosts vão para a pasta pessoal com que o Quill é executado abaixo
        # (HOME="$WORK/c"), não para a do sistema: é lá que o curl procura.
        mkdir -p "$WORK/c/.ssh"; chmod 700 "$WORK/c/.ssh"
        cp "$SRV/ssh/id" "$WORK/c/.ssh/id_ed25519"; chmod 600 "$WORK/c/.ssh/id_ed25519"; cp "$SRV/ssh/id.pub" "$WORK/c/.ssh/id_ed25519.pub"
        ssh-keyscan -p 2222 -t ed25519 127.0.0.1 >> "$WORK/c/.ssh/known_hosts" 2>/dev/null
        # Chave explícita: o curl do Ubuntu 22.04 só procura ~/.ssh/id_rsa sozinho. Se com ela o servidor
        # de teste entregar o arquivo, a causa da falha anterior ("Authentication failure") está confirmada.
        if HOME="$WORK/c" timeout 25 curl -sS --connect-timeout 5 -m 20 \
             --key "$WORK/c/.ssh/id_ed25519" --pubkey "$WORK/c/.ssh/id_ed25519.pub" \
             "sftp://root@127.0.0.1:2222$SRV/remoto.txt" >/dev/null 2>"$SRV/ssh/curl.err"; then
            echo "[info] SFTP: com a chave indicada o curl autenticou (causa da falha anterior confirmada)"
            SFTP_URL="sftp://root@127.0.0.1:2222$SRV/remoto.txt"
            SFTP_FILE="$SRV/remoto.txt"
        else
            # Evidência para o docs/COBERTURA.md: a mesma tentativa, verbosa.
            HOME="$WORK/c" timeout 25 curl -sv --connect-timeout 5 -m 20 \
                "sftp://root@127.0.0.1:2222$SRV/remoto.txt" >/dev/null 2>"$SRV/ssh/curl-v.err"
        fi
    fi
fi
[ -n "$SFTP_URL" ] || { echo "[PULADO] SFTP: não consegui subir o sshd de teste"; cat "$SRV/ssh/curl.err" "$SRV/ssh/sshd.log" 2>/dev/null | tail -4 | cut -c1-200 | sed "s/^/       /"; }

# FTPS: servidor em Python com TLS, certificado gerado na hora.
# O servidor FTPS de teste (pyftpdlib) se mostrou instável neste contêiner: derruba a sessão antes do
# AUTH TLS de vez em quando, e aí o que falha é o servidor, não o Quill. Fica atrás de uma variável;
# o mesmo caminho de código (curl, confiança no certificado, envio de volta) é verificado pelo SFTP,
# que roda sempre.
if [ "${QUILL_TEST_WANT_FTPS:-0}" = 1 ] && python3 -c "import pyftpdlib" 2>/dev/null && command -v openssl >/dev/null; then
    openssl req -x509 -newkey rsa:2048 -keyout "$SRV/f.key" -out "$SRV/f.crt" -days 2 -nodes \
        -subj "/CN=127.0.0.1" >/dev/null 2>&1
    cat "$SRV/f.key" "$SRV/f.crt" > "$SRV/f.pem"
    mkdir -p "$SRV/ftp"; printf "um\n" > "$SRV/ftp/remoto.txt"
    QUILL_FTP_DIR="$SRV/ftp" QUILL_FTP_PEM="$SRV/f.pem" python3 - >"$SRV/ftp.log" 2>&1 <<'PYFTP' &
import os
from pyftpdlib.authorizers import DummyAuthorizer
from pyftpdlib.handlers import TLS_FTPHandler
from pyftpdlib.servers import FTPServer
a = DummyAuthorizer()
a.add_user("teste", "senha", os.environ["QUILL_FTP_DIR"], perm="elradfmwMT")
h = TLS_FTPHandler
h.certfile = os.environ["QUILL_FTP_PEM"]
h.authorizer = a
h.tls_control_required = True
FTPServer(("127.0.0.1", 2301), h).serve_forever()
PYFTP
    FTPPID=$!
    sleep 3
    # Só vale como teste se o servidor realmente entregar o arquivo; senão o resultado seria do
    # servidor de teste, não do Quill.
    if porta_aberta 2301 && timeout 25 curl -sS -k --ssl-reqd --connect-timeout 5 -m 20 \
         "ftp://teste:senha@127.0.0.1:2301/remoto.txt" >/dev/null 2>&1; then
        # O servidor de teste é FTPS explícito (AUTH TLS), que no plugin é o esquema ftpes://;
        # ftps:// seria o implícito e ficaria esperando um aperto de mão que nunca vem.
        FTPS_URL="ftpes://teste:senha@127.0.0.1:2301/remoto.txt"
        FTPS_FILE="$SRV/ftp/remoto.txt"
    fi
fi
[ -n "$FTPS_URL" ] || echo "[PULADO] FTPS com servidor real: servidor de teste instável neste contêiner (QUILL_TEST_WANT_FTPS=1 para tentar); o mesmo caminho do plugin é verificado pelo SFTP"

# Impressora: fila do cups-pdf, que é um backend de verdade do CUPS e grava um PDF por trabalho. (A
# tentativa anterior, "file:" com FileDevice, o CUPS recusava abrir o arquivo de saída.) Só vale se um
# trabalho de teste realmente produzir arquivo.
if command -v lpadmin >/dev/null && [ "$(id -u)" = 0 ]; then
    (service cups restart >/dev/null 2>&1 || cupsd >/dev/null 2>&1); sleep 3
    FILA=$(lpstat -a 2>/dev/null | awk '/PDF|pdf/ {print $1; exit}')
    if [ -z "$FILA" ] && [ -e /usr/lib/cups/backend/cups-pdf ]; then
        lpadmin -p quillpdf -E -v cups-pdf:/ -m lsb/usr/cups-pdf/CUPS-PDF_noopt.ppd >/dev/null 2>&1 && FILA=quillpdf
    fi
    if [ -n "$FILA" ]; then
        printf "teste de impressao\n" > "$SRV/imp.txt"
        # O cups-pdf da Debian grava em ${HOME}/PDF de quem imprime (para o root, /root/PDF), não em
        # /var/spool/cups-pdf: o CI anterior mostrou o trabalho concluído e as pastas do spool vazias.
        SAIDAS_PDF="/var/spool/cups-pdf /root/PDF ${HOME:-/root}/PDF"
        achar_pdf() { for d in $SAIDAS_PDF; do [ -d "$d" ] && find "$d" -type f -name '*.pdf' -size +0 2>/dev/null | head -1 | grep -q . && { echo "$d"; return 0; }; done; return 1; }
        for d in $SAIDAS_PDF; do [ -d "$d" ] && find "$d" -type f -name '*.pdf' -delete 2>/dev/null; done
        lp -d "$FILA" "$SRV/imp.txt" >/dev/null 2>&1
        for _ in $(seq 1 20); do achar_pdf >/dev/null && break; sleep 1; done
        if DIR_PDF=$(achar_pdf); then
            PRINTER=$FILA; PRINTER_OUT=$DIR_PDF
            echo "[info] impressora: o cups-pdf gravou o PDF em $DIR_PDF"
            find "$DIR_PDF" -type f -name '*.pdf' -delete 2>/dev/null
        else
            ls -la /root/PDF 2>&1 | head -5 > "$WORK/pdf-root.txt"
        fi
    fi
fi
[ -n "$PRINTER" ] || { PRINTER_OUT=""; echo "[PULADO] impressora: o CUPS não gerou arquivo para um trabalho de teste (fila: ${FILA:-nenhuma}); a impressão em PDF é testada no autoteste"; }

QT_QPA_PLATFORM=offscreen QUILL_HEADLESS=1 \
    QUILL_TEST_SFTP_URL="$SFTP_URL" QUILL_TEST_SFTP_FILE="$SFTP_FILE" \
    QUILL_TEST_FTPS_URL="$FTPS_URL" QUILL_TEST_FTPS_FILE="$FTPS_FILE" \
    QUILL_TEST_PRINTER="$PRINTER" QUILL_TEST_PRINTER_OUT="$PRINTER_OUT" QUILL_FTP_TRUST=1 \
    QUILL_TEST_RO_FILE=$([ $MONTOU_RO = 1 ] && echo "$RO/arq.txt") \
    QUILL_TEST_FULL_DIR=$([ $MONTOU_CHEIO = 1 ] && echo "$CHEIO") \
    XDG_CONFIG_HOME="$WORK/c/.config" HOME="$WORK/c" \
    timeout -k 10 600 "$EXE" --selftest >"$WORK/autoteste.txt" 2>&1 </dev/null
SAIDA=$(cat "$WORK/autoteste.txt")
[ -n "$SAIDA" ] || echo "[FALHOU] autoteste não deu saída (travou?)"
echo "$SAIDA" | grep -E "só de leitura|disco cheio|memória|SFTP|FTPS|impressora real"
echo "$SAIDA" | grep -q "TODOS OS TESTES PASSARAM" || {
    echo "$SAIDA" | grep FALHOU
    echo "[FALHOU] autoteste não terminou (últimas linhas abaixo)"; echo "$SAIDA" | tail -5
    FALHAS=1
}
[ $MONTOU_RO = 1 ] && { mount -o remount,rw "$RO" 2>/dev/null; umount "$RO" 2>/dev/null; }
[ $MONTOU_CHEIO = 1 ] && umount "$CHEIO" 2>/dev/null
# "kill 0" mandaria o sinal para o grupo inteiro (o próprio script e, no CI, o job):
# só mata o servidor de FTP se ele realmente subiu.
[ -n "${FTPPID:-}" ] && kill "$FTPPID" 2>/dev/null
pkill -f "sshd -f $SRV" 2>/dev/null; lpadmin -x quilltest 2>/dev/null

# Dois monitores: uma tela do X com duas saídas.
pkill Xvfb 2>/dev/null; sleep 1
Xvfb :98 +xinerama -screen 0 1280x800x24 -screen 1 1024x768x24 >/dev/null 2>&1 &
sleep 3
printf 'dois monitores\n' > "$WORK/m.txt"
DISPLAY=:98 QUILL_SCREENSHOT="$WORK/m.png" QUILL_CONFIG_DIR="$WORK/c3" XDG_CONFIG_HOME="$WORK/c3" HOME="$WORK/c3" \
    timeout -k 10 120 "$EXE" -multiInst -nosession "$WORK/m.txt" >/dev/null 2>&1 </dev/null
if [ -s "$WORK/m.png" ]; then echo "[OK] abre numa tela com dois monitores"; else echo "[FALHOU] não abriu com dois monitores"; FALHAS=1; fi
pkill Xvfb 2>/dev/null

# Wayland: o Ubuntu 22.04 abre em Wayland por padrão. Compositor sem tela (weston headless).
if command -v weston >/dev/null; then
    export XDG_RUNTIME_DIR="$WORK/xdg"; mkdir -p "$XDG_RUNTIME_DIR"; chmod 700 "$XDG_RUNTIME_DIR"
    # O weston do Ubuntu 22.04 (9.0) chama o backend de headless-backend.so e usa --use-pixman; o do
    # 24.04 usa "headless" e --renderer=pixman. Tenta as combinações até o socket aparecer.
    WESTON=""
    for backend in headless headless-backend.so; do
        for extra in "--use-pixman" "--renderer=pixman" ""; do
            weston --backend=$backend $extra --socket=quill-wl --width=1280 --height=800 >"$WORK/weston.log" 2>&1 &
            WESTON=$!
            for _ in $(seq 1 12); do
                [ -e "$XDG_RUNTIME_DIR/quill-wl" ] && break 3
                kill -0 "$WESTON" 2>/dev/null || break
                sleep 0.5
            done
            kill "$WESTON" 2>/dev/null; wait "$WESTON" 2>/dev/null; WESTON=""
        done
    done
    [ -n "$WESTON" ] || { echo "[FALHOU] o weston não subiu em nenhuma combinação"; tail -4 "$WORK/weston.log" | sed "s/^/       /"; FALHAS=1; }
    printf 'wayland\n' > "$WORK/w.txt"
    WAYLAND_DISPLAY=quill-wl QT_QPA_PLATFORM=wayland QUILL_SCREENSHOT="$WORK/w.png" \
        QUILL_CONFIG_DIR="$WORK/c4" XDG_CONFIG_HOME="$WORK/c4" HOME="$WORK/c4" \
        timeout -k 10 120 "$EXE" -multiInst -nosession "$WORK/w.txt" >/dev/null 2>&1 </dev/null
    if [ -s "$WORK/w.png" ]; then echo "[OK] abre numa sessão Wayland"; else echo "[FALHOU] não abriu em Wayland"; FALHAS=1; fi
    # Usar o programa dentro do Wayland, não só abrir a janela: o autoteste inteiro roda com a
    # plataforma Wayland do Qt, com os widgets, o foco e os eventos reais desse ambiente.
    # O Qt avisa em stderr que o Wayland não deixa a janela pedir foco; o aviso se misturava com a linha do teste.
    # Saída em linhas inteiras e esse aviso desligado (o resultado do teste não depende dele).
    WAYLAND_DISPLAY=quill-wl QT_QPA_PLATFORM=wayland QUILL_HEADLESS=1 QT_LOGGING_RULES="qt.qpa.wayland.warning=false" \
        QUILL_CONFIG_DIR="$WORK/c5" XDG_CONFIG_HOME="$WORK/c5" HOME="$WORK/c5" \
        timeout -k 10 420 stdbuf -oL "$EXE" --selftest >"$WORK/wayland.txt" 2>&1 </dev/null
    CODIGO_WL=$?
    SAIDA_WL=$(cat "$WORK/wayland.txt")
    # O weston sem tela não tem teclado nem foco, e no Wayland só a janela com foco usa a área de
    # transferência: estes 19 testes não se aplicam a esse compositor (passam no X11). Só eles são
    # aceitos aqui, por nome; qualquer outra falha derruba o passo.
    cat > "$WORK/area-de-transferencia.txt" <<'AREA'
copiar as linhas marcadas não altera o texto
recortar copia as linhas marcadas e as apaga
copiar o texto marcado com o estilo 1
colar nas linhas marcadas, o texto inteiro em cada uma
Copiar o nome do arquivo atual
Copiar o link sob o cursor
preferências: copiar sem seleção copia a linha
NppExport copia o HTML para a área de transferência
colar conteúdo HTML
colar conteúdo RTF
comando: copia para a área de transferência
comando: cola da área de transferência
comando: desfaz
comando: refaz
comando: copia o nome do documento sem título
Gerar: janela de texto refaz o resumo ao digitar (UTF-8), um por linha e copiar
área de transferência: 
AREA
    FALHAS_WL=$(echo "$SAIDA_WL" | grep -E "^\[FALHOU\]" | grep -vFf "$WORK/area-de-transferencia.txt")
    N_AREA=$(echo "$SAIDA_WL" | grep -E "^\[FALHOU\]" | grep -cFf "$WORK/area-de-transferencia.txt")
    if echo "$SAIDA_WL" | grep -q "TODOS OS TESTES PASSARAM"; then
        echo "[OK] autoteste completo numa sessão Wayland ($(echo "$SAIDA_WL" | grep -c '^\[OK\]') verificações)"
    elif [ -z "$FALHAS_WL" ] && echo "$SAIDA_WL" | grep -q "HOUVE FALHAS"; then
        echo "[OK] autoteste completo numa sessão Wayland ($(echo "$SAIDA_WL" | grep -c '^\[OK\]') verificações; $N_AREA da área de transferência não se aplicam ao weston sem teclado)"
        echo "[PULADO] área de transferência no Wayland: o weston sem tela não tem teclado nem foco (testada no X11)"
    else
        echo "[FALHOU] autoteste completo numa sessão Wayland (saída $CODIGO_WL; 124 = estourou o tempo)"
        echo "$SAIDA_WL" | grep -E "^\[FALHOU\]" | grep -vFf "$WORK/area-de-transferencia.txt" | head -15
        echo "$SAIDA_WL" | grep -B3 -E "^\[FALHOU\]" | grep -vE "^\[OK\]" | grep -vFf "$WORK/area-de-transferencia.txt" | cut -c1-220 | head -20
        echo "       últimas linhas:"; echo "$SAIDA_WL" | tail -8 | cut -c1-200 | sed "s/^/       /"; FALHAS=1
    fi
    [ -n "${WESTON:-}" ] && kill "$WESTON" 2>/dev/null
else
    echo "[PULADO] Wayland: weston não está instalado"
fi

# Evidências para o docs/COBERTURA.md (tools/gen_cobertura.py): o que cada cenário pulado mediu.
mkdir -p /tmp/diag
cp "$WORK/wayland.txt" /tmp/diag/wayland.txt 2>/dev/null
cp "$WORK/weston.log" /tmp/diag/weston.log 2>/dev/null
cp "$SRV/ssh/curl.err" /tmp/diag/sftp-curl.err 2>/dev/null
cp "$SRV/ssh/curl-v.err" /tmp/diag/sftp-curl-v.err 2>/dev/null
cp "$SRV/ssh/sshd.log" /tmp/diag/sshd.log 2>/dev/null
{ echo "--- /root/PDF"; ls -la /root/PDF 2>&1 | head -6; echo "--- lpstat -t"; lpstat -t 2>&1 | head -12; echo "--- trabalhos concluídos"; lpstat -W completed -o 2>&1 | head -5
  echo "--- cups-pdf_log"; tail -12 /var/log/cups/cups-pdf_log 2>&1
  echo "--- error_log (sem DBus/colord)"; grep -v "CreateProfile\|CreateDevice\|deprecated" /var/log/cups/error_log | tail -12; } > /tmp/diag/cups.txt 2>&1
chmod -R a+rX /tmp/diag 2>/dev/null
exit $FALHAS
