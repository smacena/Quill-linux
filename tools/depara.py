#!/usr/bin/env python3
"""De-para automático com o Notepad++ e conferência de textos desatualizados.

Uso: python3 tools/depara.py [pasta do PowerEditor do Notepad++]
Sem a pasta do Notepad++ (como no CI), roda só as conferências do repositório.
Sai com código 1 se achar qualquer diferença.
"""
import glob, os, re, shutil, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
os.chdir(ROOT)
NPP = sys.argv[1] if len(sys.argv) > 1 else os.environ.get("NPP_POWEREDITOR", "/home/user/notepad-plus-plus/notepad-plus-plus/PowerEditor")
problems = []


def read(p):
    return open(p, encoding="utf-8", errors="replace").read()


def code():
    return "".join(read(f) for pat in ("app/src/*", "plugins/**/*.cpp") for f in glob.glob(pat, recursive=True) if os.path.isfile(f))


# 1. Repositório: textos desatualizados.
STALE = ["decisão pendente", "Entra na fase F7", "não é publicado", "até 30%", "parar em 30%", "por decisão do dono: não publicar"]
for f in glob.glob("**/*.md", recursive=True) + glob.glob("sdk/tools/*.py") + glob.glob(".github/**/*.yml", recursive=True) + ["CLAUDE.md"]:
    if f.startswith(("build", "third_party", "dist")) or "AUDITORIA" in f:
        continue
    t = read(f)
    for s in STALE:
        if s in t:
            problems.append(f"texto desatualizado em {f}: '{s}'")
par = read("docs/PARITY.md")
if re.search(r"^- \[[ ~]\] ", par.split("## Lembrete final")[0], re.M):
    problems.append("PARITY tem item [ ] ou [~] antes do lembrete final")
# 1b. Arquivo .desktop válido (é por ele que o gerenciador de arquivos abre o Quill).
if shutil.which("desktop-file-validate"):
    r = subprocess.run(["desktop-file-validate", "packaging/quill.desktop"], capture_output=True, text=True)
    for line in (r.stdout + r.stderr).splitlines():
        if "hint:" not in line:          # hints são só sugestões de catálogo, não erros
            problems.append("quill.desktop: " + line.strip())
else:
    print("(desktop-file-validate não instalado: conferência do .desktop ignorada)")

# 1c. Buffers do SCI_GETTEXTRANGEFULL: o Scintilla grava o terminador no fim do intervalo, então a alocação
# precisa de um byte a mais. Um buffer sem o "+ 1" corrompe a memória (já derrubou o programa uma vez).
for src in sorted(glob.glob("app/src/*.cpp") + glob.glob("plugins/**/*.cpp", recursive=True)):
    linhas = read(src).splitlines()
    for n, linha in enumerate(linhas):
        if "SCI_GETTEXTRANGEFULL" not in linha:
            continue
        anteriores = [c for c in linhas[max(0, n - 12):n] if re.search(r"(QByteArray|std::string|std::vector<char>)\s+\w+\(", c)]
        if not anteriores:
            problems.append(f"{src}:{n + 1}: não achei a alocação do buffer do SCI_GETTEXTRANGEFULL")
        elif "+ 1" not in anteriores[-1] and "+1" not in anteriores[-1]:
            problems.append(f"{src}:{n + 1}: buffer do SCI_GETTEXTRANGEFULL sem o byte do terminador: {anteriores[-1].strip()}")

# 2. Versão igual em todos os lugares.
ver = re.search(r'STRING "([\d.]+)"', read("sdk/include/QuillSdkVersion.h")).group(1)
for f, pat in (("CMakeLists.txt", r'CPACK_PACKAGE_VERSION "([\d.]+)"'), ("sdk/CMakeLists.txt", r"VERSION ([\d.]+) LANGUAGES"),
               ("packaging/appimage/build-appimage.sh", r":-([\d.]+)\}")):
    m = re.search(pat, read(f))
    if not m or m.group(1) != ver:
        problems.append(f"versão diferente em {f}: {m.group(1) if m else '?'} (esperado {ver})")
if f"linux-v{ver}" not in par:
    problems.append(f"PARITY não cita a release linux-v{ver}")
# 3. API de plugins: tudo o que o header declara está em supported.txt.
hdr = read("sdk/include/Notepad_plus_msgs.h")
msgs = set(re.findall(r"^\s*#define\s+((?:NPPM|NPPN)_[A-Z0-9_]+)", hdr, re.M)) - {"NPPN_FIRST"}
sup = {l.strip() for l in read("sdk/support/supported.txt").splitlines() if l.strip() and not l.startswith("#")}
if msgs - sup:
    problems.append(f"mensagens sem suporte: {sorted(msgs - sup)}")

# 4. Contra o Notepad++ (só se o código dele estiver disponível).
if os.path.isdir(NPP):
    src = code()
    idm = set()
    for f in glob.glob(NPP + "/src/**/menuCmdID.h", recursive=True) + glob.glob(NPP + "/src/**/resource.h", recursive=True):
        idm |= set(re.findall(r"^\s*#define\s+(IDM_\w+)", read(f), re.M))
    ranges = re.compile(r"(_FIRST|_LAST|LASTONE|_LIMIT|_END|EXISTCMDPOSITION|^IDM_MISC$|^IDM_DROPLIST_LIST$|^IDM_FORMAT_ENCODE$|^IDM_LANG_EXTERNAL$|^IDM_EXPORT_FUNC_LIST_AND_QUIT$)")  # o último só é definido no Notepad++, nunca usado
    miss = sorted(n for n in idm if n not in src and not ranges.search(n))
    if miss:
        problems.append(f"IDM sem tratamento: {miss}")
    flags = set(re.findall(r'L"(-[A-Za-z]+)=?"', read(NPP + "/src/Parameters.cpp")))
    main = read("app/src/main.cpp")
    miss = sorted(f for f in flags if f not in main)
    if miss:
        problems.append(f"opções de linha de comando sem tratamento: {miss}")
    for sub, mine in (("installer/themes", "app/themes"), ("installer/functionList", "app/functionList"), ("installer/APIs", "app/apis"),
                      ("installer/nativeLang", "app/nativeLang"), ("bin/userDefineLangs", "app/udl")):
        a = {os.path.basename(x) for x in glob.glob(f"{NPP}/{sub}/*.xml")}
        b = {os.path.basename(x) for x in glob.glob(f"{mine}/*.xml")}
        if a - b:
            problems.append(f"{sub}: faltam {sorted(a - b)}")
else:
    print("(código do Notepad++ não encontrado: conferências contra ele ignoradas)")

for p in problems:
    print("DIFERENÇA:", p)
print("de-para: ok" if not problems else f"de-para: {len(problems)} diferença(s)")
sys.exit(1 if problems else 0)
