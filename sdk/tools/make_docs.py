#!/usr/bin/env python3
"""Gera sdk/docs/MESSAGES.md e sdk/docs/UNSUPPORTED.md.

Lê include/Notepad_plus_msgs.h e support/supported.txt. A descrição de cada
mensagem vem dos comentários do próprio header (são os comentários do Notepad++).
O CI roda este script e falha se os arquivos gerados estiverem fora de sincronia.

Uso: python3 sdk/tools/make_docs.py
"""
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parents[1]
HEADER = ROOT / "include" / "Notepad_plus_msgs.h"
SUPPORTED = ROOT / "support" / "supported.txt"
DOCS = ROOT / "docs"

DEFINE_RE = re.compile(r"^\s*#define\s+((?:NPPM|NPPN)_[A-Z0-9_]+)\b")
EXCLUDED = {"NPPN_FIRST"}  # marcador do enum de notificações, não é mensagem

# Conceitos que não existem no Linux (pelo nome da mensagem).
WINDOWS_RE = re.compile(r"WINDOWSVERSION|WINVER|PLATFORM")
# Dependem da escolha do toolkit de interface (decisão pendente). Pelo nome.
TOOLKIT_RE = re.compile(
    r"DMM|DLG|DIALOG|DOCK|TOOLBAR|TOOLBUTTON|TABBAR|TABCOLOR|TABCONTEXT|MENUHANDLE|"
    r"MENUITEMCHECK|HIDEMENU|MENUHIDDEN|ICON|BITMAP|DARKMODE"
)


def parse_messages(text):
    """Devolve [(nome, comentário_linhas)] na ordem do header."""
    lines = text.splitlines()
    messages = []
    for i, line in enumerate(lines):
        m = DEFINE_RE.match(line)
        if not m or m.group(1) in EXCLUDED:
            continue
        comment = []
        for follow in lines[i + 1:]:
            stripped = follow.strip()
            if not stripped.startswith("//"):
                break
            comment.append(stripped[2:].strip())
        messages.append((m.group(1), [c for c in comment if c]))
    return messages


def load_supported():
    names = set()
    for raw in SUPPORTED.read_text(encoding="utf-8").splitlines():
        raw = raw.strip()
        if raw and not raw.startswith("#"):
            names.add(raw)
    return names


def classify(name, comment, supported):
    if name in supported:
        return "Suportada"
    if name.endswith("_DEPRECATED"):
        return "Obsoleta"
    if WINDOWS_RE.search(name):
        return "Somente Windows"
    if TOOLKIT_RE.search(name):
        return "Depende do toolkit"
    return "Planejada"


REASONS = {
    "Suportada": "Tratada pelo host do Quill (app/src/PluginHost.cpp e PluginManager.cpp).",
    "Planejada": "Ainda não implementada. Entra na fase F7 do plano (plugins).",
    "Depende do toolkit": "Depende da escolha do toolkit de interface (Qt ou GTK). Decisão pendente.",
    "Somente Windows": "Usa conceito exclusivo do Windows (versão, plataforma). Sem equivalente no Linux.",
    "Obsoleta": "Marcada como obsoleta no Notepad++. Não será implementada no Quill.",
}


def example_for(name):
    return (
        "```cpp\n"
        f"::SendMessage(nppData._nppHandle, {name}, wParam, lParam);\n"
        "```"
    )


def write_messages(messages, supported):
    out = [
        "# Mensagens da API de plugins",
        "",
        "> Gerado por `sdk/tools/make_docs.py` a partir de `sdk/include/Notepad_plus_msgs.h`.",
        "> Não edite à mão. As descrições são os comentários do header, que vêm do Notepad++.",
        "",
        "Para cada mensagem: assinatura (primeira linha do comentário), descrição, status no Quill para Linux e um exemplo de uso.",
        "O exemplo é mecânico e mostra a chamada. Para um exemplo completo, veja `sdk/examples/hello/HelloPlugin.cpp`.",
        "",
    ]
    for prefix, title in (("NPPM_", "Mensagens do plugin para o Notepad++ (`NPPM_`)"),
                          ("NPPN_", "Notificações do Notepad++ para o plugin (`NPPN_`)")):
        out.append(f"## {title}")
        out.append("")
        for name, comment in messages:
            if not name.startswith(prefix):
                continue
            status = classify(name, comment, supported)
            signature = comment[0] if comment else "(sem descrição no header)"
            body = comment[1:]
            out.append(f"### `{name}`")
            out.append("")
            out.append(f"- **Status:** {status}")
            out.append(f"- **Assinatura:** `{signature}`")
            out.append("")
            if body:
                for line in body:
                    out.append(line)
                out.append("")
            if prefix == "NPPM_":
                out.append(example_for(name))
                out.append("")
    return "\n".join(out).rstrip() + "\n"


def write_unsupported(messages, supported):
    counts = {}
    rows = []
    for name, comment in messages:
        status = classify(name, comment, supported)
        counts[status] = counts.get(status, 0) + 1
        if status != "Suportada":
            rows.append((name, status))
    out = [
        "# Mensagens ainda não suportadas",
        "",
        "> Gerado por `sdk/tools/make_docs.py`. Não edite à mão.",
        "",
        "Regra para plugins: uma mensagem não suportada devolve `0` ao plugin e o host registra um aviso com o nome da mensagem.",
        "O plugin não recebe erro silencioso: o aviso aparece no log do Quill.",
        "",
        "## Resumo",
        "",
        "| Status | Quantidade |",
        "|---|---|",
    ]
    for status in ("Suportada", "Planejada", "Depende do toolkit", "Somente Windows", "Obsoleta"):
        out.append(f"| {status} | {counts.get(status, 0)} |")
    out += ["", "## Lista", "", "| Mensagem | Status | Motivo |", "|---|---|---|"]
    for name, status in rows:
        out.append(f"| `{name}` | {status} | {REASONS[status]} |")
    return "\n".join(out).rstrip() + "\n"


def main():
    text = HEADER.read_text(encoding="utf-8", errors="replace")
    messages = parse_messages(text)
    supported = load_supported()
    unknown = supported - {name for name, _ in messages}
    if unknown:
        print(f"erro: supported.txt cita mensagens que não existem no header: {sorted(unknown)}", file=sys.stderr)
        return 1
    DOCS.mkdir(parents=True, exist_ok=True)
    (DOCS / "MESSAGES.md").write_text(write_messages(messages, supported), encoding="utf-8")
    (DOCS / "UNSUPPORTED.md").write_text(write_unsupported(messages, supported), encoding="utf-8")
    total = len(messages)
    print(f"ok: {total} mensagens, {len(supported)} suportada(s)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
