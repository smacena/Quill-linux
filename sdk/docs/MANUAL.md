# Manual do SDK de plugins do Quill para Linux

Este manual explica como escrever, compilar, instalar, testar, distribuir e atualizar um plugin do Quill. A API segue a do Notepad++ (mesmos nomes de funções, mensagens `NPPM_` e `NPPN_`, comandos `IDM_` e mensagens do Scintilla `SCI_`), o que permite portar plugins de código aberto do Notepad++ com poucas mudanças.

Referências que acompanham este manual:

- `docs/MESSAGES.md`: as 150 mensagens `NPPM_`/`NPPN_`, com assinatura e descrição.
- `docs/UNSUPPORTED.md`: o que o host não trata (hoje nada).
- `examples/hello/`: plugin mínimo.
- `../plugins/`: 12 plugins completos (MIME Tools, Converter, NppExport, JSON Viewer, XML Tools, Hex Editor, Compare, Spell Check, NppExec, Explorer, Markdown Viewer, FTP), que servem de modelo.
- `../plugins/common/PluginHelpers.h`: funções auxiliares usadas por esses plugins.

## 1. Conceitos

- Um plugin é uma biblioteca compartilhada (`.so`) carregada pelo Quill ao iniciar. Ele roda **no processo e na thread da interface** do Quill: não bloqueie por muito tempo e não toque na interface fora dessa thread.
- O plugin fala com o editor por mensagens: `SendMessage(HWND, mensagem, wParam, lParam)`. O destino é o host (`_nppHandle`) ou um editor Scintilla (`_scintillaMainHandle`, `_scintillaSecondHandle`).
- O host fala com o plugin chamando funções exportadas (seção 3) e enviando notificações (`beNotified`).
- Plugins do Windows (`.dll`) **não rodam** no Quill. Quem quiser um plugin do Notepad++ precisa recompilar o código-fonte com este SDK.
- Interface gráfica: o Quill usa **Qt 6 Widgets**. Um plugin que precisa de janelas, painéis ou diálogos usa o Qt 6 do próprio sistema (liga com `Qt6::Widgets`). Plugins sem interface não precisam do Qt.

## 2. Preparar o ambiente

Ubuntu 22.04 ou mais novo:

```sh
sudo apt install cmake g++ pkg-config qt6-base-dev
```

Obtenha o SDK de uma destas formas:

- dentro do repositório: a pasta `sdk/`;
- pelo pacote: `sh sdk/tools/package.sh` gera `dist/quill-sdk-<versão>.tar.gz`; descompacte onde quiser.

Cabeçalhos em `sdk/include/`:

| Arquivo | Conteúdo |
|---|---|
| `QuillPluginKit.h` | Inclua este. Traz os tipos do Windows usados pela API, `NppData`, `FuncItem`, `ShortcutKey`, conversões de texto e `QUILL_DECLARE_API_VERSION`. |
| `PluginInterface.h` | Contrato de exports (`setInfo`, `getName`, `getFuncsArray`, `beNotified`, `messageProc`, `isUnicode`) e as estruturas. |
| `Notepad_plus_msgs.h` | Todas as mensagens `NPPM_` e `NPPN_`. |
| `menuCmdID.h` | Comandos de menu `IDM_` (use com `NPPM_MENUCOMMAND`). |
| `Scintilla.h`, `Sci_Position.h` | Mensagens do editor `SCI_`, `SCN_`, `SC_`. |
| `QuillDocking.h` | Painéis acopláveis (`tTbData`, `DWS_*`). |
| `QuillPlatform.h` | `BOOL`, `HWND`, `WPARAM`, `LPARAM`, `MB_OK` e afins, definidos para Linux. |
| `QuillSdkVersion.h` | `QUILL_SDK_API_VERSION`. |

## 3. Plugin mínimo

Crie uma pasta com dois arquivos.

`CMakeLists.txt`:

```cmake
cmake_minimum_required(VERSION 3.21)
project(MeuPlugin LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)          # só os exports ficam visíveis
set(SDK "/caminho/do/sdk" CACHE PATH "pasta do SDK")
add_library(meuplugin MODULE MeuPlugin.cpp)
target_include_directories(meuplugin PRIVATE ${SDK}/include)
set_target_properties(meuplugin PROPERTIES PREFIX "" OUTPUT_NAME "meuplugin")   # gera meuplugin.so
# Com interface Qt:
#   find_package(Qt6 REQUIRED COMPONENTS Widgets)
#   target_link_libraries(meuplugin PRIVATE Qt6::Widgets)
```

`MeuPlugin.cpp`:

```cpp
#include "QuillPluginKit.h"

namespace {
NppData g_nppData;
FuncItem g_funcs[1];

void dizOla() {
    HWND editor = quill::current_scintilla(g_nppData);                       // editor ativo
    const char* texto = "Olá!";
    SendMessage(editor, SCI_REPLACESEL, 0, reinterpret_cast<LPARAM>(texto)); // escreve no cursor
}
}  // namespace

QUILL_DECLARE_API_VERSION()    // exporta a versão da API; o host recusa o plugin se não bater

extern "C" QUILL_EXPORT void setInfo(NppData data) { g_nppData = data; }
extern "C" QUILL_EXPORT const wchar_t* getName() { return L"Meu plugin"; }
extern "C" QUILL_EXPORT FuncItem* getFuncsArray(int* count) {
    quill::copy_wide(g_funcs[0]._itemName, menuItemSize, L"Dizer olá");
    g_funcs[0]._pFunc = dizOla;
    g_funcs[0]._cmdID = 0;          // o host escolhe o ID real
    g_funcs[0]._init2Check = false;
    g_funcs[0]._pShKey = nullptr;   // ou um ShortcutKey* para um atalho padrão
    *count = 1;
    return g_funcs;
}
extern "C" QUILL_EXPORT void beNotified(SCNotification*) {}
extern "C" QUILL_EXPORT LRESULT messageProc(UINT, WPARAM, LPARAM) { return TRUE; }
extern "C" QUILL_EXPORT BOOL isUnicode() { return TRUE; }
```

Compile e instale:

```sh
cmake -S . -B build -DSDK=/caminho/do/sdk && cmake --build build
mkdir -p ~/.local/share/quill/plugins && cp build/meuplugin.so ~/.local/share/quill/plugins/
```

Abra o Quill: o menu **Plugins > Meu plugin > Dizer olá** aparece.

### Os seis exports obrigatórios

| Export | Quando é chamado | O que fazer |
|---|---|---|
| `quillGetSdkApiVersion` (por `QUILL_DECLARE_API_VERSION()`) | antes de tudo | devolve `QUILL_SDK_API_VERSION`; diferente do host = plugin recusado |
| `setInfo(NppData)` | logo depois de aceito | guarde o `NppData` (handles do host e dos dois editores) |
| `getName()` | ao montar o menu | nome do plugin (aparece em Plugins) |
| `getFuncsArray(int*)` | ao montar o menu | vetor de `FuncItem` (um por item de menu) e a quantidade |
| `beNotified(SCNotification*)` | a cada notificação | trate `NPPN_*` e `SCN_*` (seção 6) |
| `messageProc(UINT, WPARAM, LPARAM)` | quando outro plugin manda `NPPM_MSGTOPLUGIN` | responda ou devolva `TRUE` |
| `isUnicode()` | ao carregar | devolva `TRUE` |

`FuncItem`: `_itemName` (até `menuItemSize` caracteres), `_pFunc` (`void(*)()`), `_cmdID` (preenchido pelo host; use-o em `NPPM_SETMENUITEMCHECK` etc.), `_init2Check` (item começa marcado) e `_pShKey` (atalho padrão). Um item com o nome `-SEPARATOR-` vira separador.

### Atalho padrão

```cpp
static ShortcutKey atalho = { true /*Ctrl*/, true /*Alt*/, false /*Shift*/, 0x78 /*F9*/ };
g_funcs[0]._pShKey = &atalho;
```

`_key` usa códigos de tecla virtual do Windows (`VK_`): letras maiúsculas ASCII, `0x70` a `0x87` para F1 a F24, etc. O usuário pode trocar o atalho no Mapeador de atalhos (aba "Plugin commands").

## 4. Texto, `wchar_t` e UTF-8

No Linux `wchar_t` tem 32 bits. A API usa `wchar_t` para nomes e caminhos, e o Scintilla trabalha em **UTF-8**. Converta com:

```cpp
std::wstring wide = quill::utf8_to_wide("açaí");
std::string  utf8 = quill::wide_to_utf8(L"açaí");
quill::copy_wide(buffer, capacidade, L"texto");    // copia com terminador, sem estourar o buffer
```

Caminhos de arquivo devolvidos pelo host (`NPPM_GETFULLCURRENTPATH`, `NPPM_GETFILENAME`...) vêm em `wchar_t`. Nas mensagens "ANSI"/UTF-8 (por exemplo `NPPM_GETSESSIONFILES`, `NPPM_GETOPENFILENAMES_DEPRECATED`) os buffers são `char` em UTF-8 e têm `MAX_PATH` (4096) bytes.

## 5. Falando com o host e com o editor

```cpp
// Mensagem ao host:
SendMessage(g_nppData._nppHandle, NPPM_GETFULLCURRENTPATH, 4096, (LPARAM)buffer);
// Comando de menu qualquer do Notepad++ (qualquer IDM_ de menuCmdID.h que exista no Quill):
SendMessage(g_nppData._nppHandle, NPPM_MENUCOMMAND, 0, IDM_EDIT_UPPERCASE);
// Mensagem ao editor ativo:
HWND editor = quill::current_scintilla(g_nppData);
SendMessage(editor, SCI_GETLENGTH, 0, 0);
```

- `_scintillaMainHandle` e `_scintillaSecondHandle` são identificadores das duas vistas. `quill::current_scintilla` devolve a ativa (`NPPM_GETCURRENTSCINTILLA`).
- Toda mensagem `SCI_*` é aceita nesses handles. Mensagens que recebem ponteiro (`SCI_GETTEXT`, `SCI_REPLACESEL`...) funcionam como no Scintilla: o texto é UTF-8.
- Um editor criado pelo plugin (`NPPM_CREATESCINTILLAHANDLE`) devolve um ponteiro próprio, que também aceita `SCI_*`.
- `MessageBox(hwnd, texto, título, MB_OK...)` mostra uma caixa do Qt e devolve `IDOK`, `IDYES`...
- Se uma mensagem do host não for tratada, `SendMessage` devolve `0` e o log do Quill registra o nome dela (hoje as 150 mensagens são tratadas).

### Identificadores de documento (buffer IDs)

No Quill o **ID do buffer é o índice da aba** (base 0). `NPPM_GETCURRENTBUFFERID`, `NPPM_GETBUFFERIDFROMPOS`, `NPPM_GETFULLPATHFROMBUFFERID`, `NPPM_SETBUFFERENCODING` etc. usam esse número. Ele muda se as abas forem reordenadas ou fechadas; guarde o caminho do arquivo, não o ID, quando precisar identificar um documento por muito tempo.

### Funções auxiliares prontas

`plugins/common/PluginHelpers.h` (copie para o seu projeto se quiser) tem:

| Função | O que faz |
|---|---|
| `qp::sci(view, msg, w, l)` | atalho para `SendMessage` no editor |
| `qp::currentView(data)` | editor ativo |
| `qp::selectedText(view)` / `qp::allText(view)` | seleção / documento inteiro, em UTF-8 |
| `qp::replaceSelection(view, texto)` | troca a seleção e a mantém selecionada |
| `qp::hasSelection(view)` | há seleção? |
| `qp::currentPath(data)` | caminho do documento ativo (vazio se não salvo) |
| `qp::message(data, texto, título)` | caixa de mensagem |
| `qp::newDocumentWithText(data, texto)` | abre um documento novo com o texto |
| `qp::setItem(item, nome, func)` | preenche um `FuncItem` |
| `QUILL_PLUGIN_BASE_EXPORTS(NOME, N, INIT)` / `QUILL_PLUGIN_EXPORTS_NOTIFY(NOME, N, INIT, NOTIFY)` | geram os exports obrigatórios; `INIT` devolve o vetor de `FuncItem` |

Exemplo completo com as macros:

```cpp
#include "../common/PluginHelpers.h"
namespace {
NppData g_nppData;                     // a macro usa este nome
FuncItem g_funcs[2];
void maiuscula() {
    HWND v = qp::currentView(g_nppData);
    if (qp::hasSelection(v)) qp::replaceSelection(v, /* ... */ qp::selectedText(v));
}
void sobre() { qp::message(g_nppData, "Meu plugin 1.0", "Sobre"); }
FuncItem* funcs() {
    qp::setItem(g_funcs[0], L"Maiúscula", maiuscula);
    qp::setItem(g_funcs[1], L"Sobre", sobre);
    return g_funcs;
}
}  // namespace
QUILL_PLUGIN_BASE_EXPORTS(L"Meu plugin", 2, funcs)
```

## 6. Notificações

`beNotified` recebe um `SCNotification`. Para as do host, `notification->nmhdr.code` é o `NPPN_*` e `nmhdr.idFrom` leva o ID do buffer (índice da aba) quando se aplica. As que existem (veja `docs/MESSAGES.md`):

| Grupo | Notificações |
|---|---|
| Ciclo de vida | `NPPN_READY`, `NPPN_TBMODIFICATION` (hora de registrar ícones da barra), `NPPN_BEFORESHUTDOWN`, `NPPN_CANCELSHUTDOWN`, `NPPN_SHUTDOWN` |
| Arquivos | `NPPN_FILEBEFOREOPEN`, `NPPN_FILEOPENED`, `NPPN_FILELOADFAILED`, `NPPN_FILEBEFORESAVE`, `NPPN_FILESAVED`, `NPPN_FILEBEFORECLOSE`, `NPPN_FILECLOSED`, `NPPN_FILEBEFORERENAME`, `NPPN_FILERENAMECANCEL`, `NPPN_FILERENAMED`, `NPPN_FILEBEFOREDELETE`, `NPPN_FILEDELETEFAILED`, `NPPN_FILEDELETED`, `NPPN_BEFOREFILELOADED`... |
| Documento | `NPPN_BUFFERACTIVATED`, `NPPN_LANGCHANGED`, `NPPN_READONLYCHANGED`, `NPPN_DOCORDERCHANGED`, `NPPN_GLOBALMODIFIED` (arquivo mudou no disco), `NPPN_SNAPSHOTDIRTYFILELOADED`, `NPPN_EXTERNALLEXERBUFFER` |
| Aparência e idioma | `NPPN_DARKMODECHANGED`, `NPPN_WORDSTYLESUPDATED`, `NPPN_NATIVELANGCHANGED`, `NPPN_SHORTCUTREMAPPED` |
| Linha de comando | `NPPN_CMDLINEPLUGINMSG` (`-pluginMessage=...`) |
| Do editor | `SCN_MODIFIED` (com a máscara escolhida em `NPPM_SETMODEVENTMASK`), `SCN_CHARADDED`, `SCN_UPDATEUI`, `SCN_SAVEPOINTREACHED`, `SCN_SAVEPOINTLEFT`, `SCN_MARGINCLICK`, `SCN_DOUBLECLICK`, `SCN_ZOOM`, `SCN_DWELLSTART`, `SCN_DWELLEND` |

Exemplo:

```cpp
void onNotify(SCNotification* n) {
    switch (n->nmhdr.code) {
        case NPPN_READY: /* o Quill terminou de iniciar */ break;
        case NPPN_FILESAVED: { /* n->nmhdr.idFrom = ID do buffer salvo */ } break;
        case SCN_CHARADDED: /* n->ch = caractere digitado */ break;
    }
}
QUILL_PLUGIN_EXPORTS_NOTIFY(L"Meu plugin", 2, funcs, onNotify)
```

Regras: não demore dentro de `beNotified`; evite reentrar (não feche o documento que está sendo salvo, por exemplo); o `nmhdr.hwndFrom` identifica a vista do editor nas notificações `SCN_`.

## 7. Interface com o Qt

O plugin liga com `Qt6::Widgets` e usa o mesmo Qt do Quill (a mesma versão maior do sistema: um plugin feito com Qt 6.2 funciona com o Quill de Qt 6.2). Diálogos podem ser abertos direto, com `QDialog::exec()`, `QInputDialog`, `QFileDialog` etc. Sem pai (`nullptr`) o diálogo ainda fica sobre a janela do Quill.

Evite `QDialog` com `exec()` dentro de `beNotified`.

### Painéis acopláveis

O `hClient` é um `QWidget*` do plugin:

```cpp
#include "QuillDocking.h"
#include <QListWidget>

QListWidget* g_painel = nullptr;
tTbData g_dados{};

void criaPainel() {
    g_painel = new QListWidget;
    g_painel->setAccessibleName("Minha lista");          // leitores de tela
    g_dados.hClient = g_painel;
    g_dados.pszName = L"Minha lista";
    g_dados.dlgID = 0;                                   // índice do comando do plugin que abre/fecha o painel
    g_dados.uMask = DWS_DF_CONT_LEFT | DWS_ADDINFO;      // nasce à esquerda
    g_dados.pszModuleName = L"Meu plugin";
    SendMessage(g_nppData._nppHandle, NPPM_DMMREGASDCKDLG, 0, reinterpret_cast<LPARAM>(&g_dados));
}
void mostra() { SendMessage(g_nppData._nppHandle, NPPM_DMMSHOW, 0, reinterpret_cast<LPARAM>(g_painel)); }
void esconde() { SendMessage(g_nppData._nppHandle, NPPM_DMMHIDE, 0, reinterpret_cast<LPARAM>(g_painel)); }
```

Mensagens de painel: `NPPM_DMMREGASDCKDLG`, `NPPM_DMMSHOW`, `NPPM_DMMHIDE`, `NPPM_DMMUPDATEDISPINFO`, `NPPM_DMMVIEWOTHERTAB`, `NPPM_DMMGETPLUGINHWNDBYNAME`. O painel aparece em **Exibir > Gerenciador de painéis** e guarda o lado e o tamanho entre aberturas. Veja `plugins/explorer/` e `plugins/markdown/`.

### Ícones na barra de ferramentas

Em `NPPN_TBMODIFICATION`:

```cpp
toolbarIconsWithDarkMode icones{};
icones.hToolbarBmp = (HBITMAP)"/caminho/icone.png";          // no Quill os três campos são char* com o caminho (PNG ou SVG)
icones.hToolbarIcon = (HICON)"/caminho/icone.png";
icones.hToolbarIconDarkMode = (HICON)"/caminho/icone-escuro.png";
SendMessage(g_nppData._nppHandle, NPPM_ADDTOOLBARICON_FORDARKMODE, g_funcs[0]._cmdID, (LPARAM)&icones);
```

O terceiro campo é a imagem do modo escuro. A mensagem antiga `NPPM_ADDTOOLBARICON_DEPRECATED` (struct `toolbarIcons`, só dois campos) também funciona.

### Modo escuro

`NPPM_ISDARKMODEENABLED`, `NPPM_GETDARKMODECOLORS` (12 cores) e `NPPN_DARKMODECHANGED`. Como o Quill aplica a paleta do Qt, widgets Qt já saem na cor certa; use `NPPM_DARKMODESUBCLASSANDTHEME` se precisar forçar.

## 8. Receitas

**Ler e gravar o documento**

```cpp
HWND v = quill::current_scintilla(g_nppData);
LRESULT n = SendMessage(v, SCI_GETLENGTH, 0, 0);
std::string texto(n + 1, '\0');
SendMessage(v, SCI_GETTEXT, n + 1, (LPARAM)texto.data());
```

**Marcar linhas (marcadores próprios)**

```cpp
int id = 0;
SendMessage(g_nppData._nppHandle, NPPM_ALLOCATEMARKER, 1, (LPARAM)&id);     // reserva um marcador livre
SendMessage(v, SCI_MARKERDEFINE, id, SC_MARK_BACKGROUND);
SendMessage(v, SCI_MARKERSETBACK, id, 0xC8F0C8);                              // 0xBBGGRR
SendMessage(v, SCI_MARKERADD, linha, id);
```

Para realces dentro da linha use `NPPM_ALLOCATEINDICATOR` e `SCI_INDICATORFILLRANGE` (veja `plugins/compare/`).

**Abrir um arquivo / ler o caminho atual**

```cpp
SendMessage(g_nppData._nppHandle, NPPM_DOOPEN, 0, (LPARAM)L"/home/eu/a.txt");
wchar_t caminho[4096];
SendMessage(g_nppData._nppHandle, NPPM_GETFULLCURRENTPATH, 4096, (LPARAM)caminho);
```

**Marcar um item de menu**: `SendMessage(host, NPPM_SETMENUITEMCHECK, g_funcs[i]._cmdID, TRUE);`

**Falar com outro plugin**

```cpp
CommunicationInfo ci{ 1 /*mensagem interna*/, L"meuplugin.so", dados };
SendMessage(host, NPPM_MSGTOPLUGIN, (WPARAM)L"outroplugin.so", (LPARAM)&ci);   // wParam: wchar_t* com o nome do módulo; chega no messageProc dele
// Devolve TRUE se o plugin existe. O nome pode vir com ou sem ".so", sem diferenciar maiúsculas.
```

**Configuração do plugin**: `NPPM_GETPLUGINSCONFIGDIR` devolve a pasta (`~/.config/quill/plugins/Config`); grave seus arquivos ali. Para preferências simples também dá para usar `QSettings("Quill", "Quill")` com um prefixo próprio (`meuplugin/...`), como os plugins do Quill fazem.

**Programa externo**: `QProcess` (veja `plugins/exec/`, `plugins/ftp/`, `plugins/xmltools/`). Prefira processos assíncronos ou com tempo limite.

**Lexer próprio (linguagem nova)**: uma biblioteca no formato do Lexilla (`GetLexerCount`, `GetLexerName`, `CreateLexer`) colocada em `~/.local/share/quill/lexers` aparece em **Linguagem > Linguagens externas**.

## 9. Instalação e carregamento

Ordem de busca (o primeiro arquivo com um dado nome vale):

1. `QUILL_PLUGIN_DIR`, se a variável estiver definida (só ela);
2. `~/.local/share/quill/plugins/` (plugins do usuário);
3. `<prefixo>/share/quill/plugins/` e `<build>/plugins-out/` (os que acompanham o Quill).

- Só arquivos `.so` são lidos. Um `.so` com versão de API diferente é recusado (mensagem em `stderr`: `[plugins] recusado (versão da API)`).
- A biblioteca **nunca é descarregada** (`dlclose`) enquanto o Quill roda; não dependa de destrutores ao fechar, use `NPPN_SHUTDOWN`.
- Desativar sem apagar: **Configurações > Plugins...** (aba Instalados) ou `-noPlugin` na linha de comando para iniciar sem nenhum.
- A mudança entra no próximo início do Quill.

## 10. Distribuir e atualizar

Para um plugin atualizável pelo Quill, ponha ao lado do `.so` um `<nome>.json`:

```json
{ "name": "Meu plugin", "version": "1.0.0", "manifestUrl": "https://exemplo.com/meuplugin/manifesto.json" }
```

e publique no endereço do manifesto:

```json
{ "version": "1.1.0", "url": "https://exemplo.com/meuplugin/meuplugin-1.1.0.so" }
```

Em **Configurações > Plugins... > Updates**, "Check for updates" compara as versões (números separados por ponto) e "Update the selected plugin" baixa o `.so` novo (usa o `curl`), guardando o antigo como `<nome>.so.old`. A troca vale no próximo início.

O catálogo oficial do Notepad++ (aba Available) lista os plugins do Windows e mostra quais têm equivalente já incluído no Quill.

## 11. Testar

Sem abrir o aplicativo: o host de teste do SDK (`sdk/tests/host/MockHost.cpp`) carrega o plugin, confere o menu e as notificações e a recusa de versão errada:

```sh
cmake -S sdk -B build-sdk && cmake --build build-sdk && ctest --test-dir build-sdk --output-on-failure
```

Com o aplicativo: o `--selftest` do Quill (`app/src/SelfTest.cpp`) mostra como carregar a pasta de plugins numa janela de teste, disparar o item de menu por nome (`triggerAction("Meu item")`) e conferir o documento. Para ver o que seu plugin envia ao host, rode o Quill de um terminal: avisos de mensagens e erros de carga saem em `stderr`.

## 12. Compatibilidade com o Notepad++

| Notepad++ (Windows) | Quill (Linux) |
|---|---|
| `.dll` | `.so` |
| `wchar_t` de 16 bits | `wchar_t` de 32 bits (`quill::utf8_to_wide` / `wide_to_utf8`) |
| `HWND`, `HICON`, `HBITMAP` | ponteiros opacos; em painéis `hClient` é `QWidget*`; em ícones, caminhos `const char*` |
| `DllMain` | não existe; use `setInfo` e `NPPN_READY`/`NPPN_SHUTDOWN` |
| `CreateWindow`, `DialogBox`, GDI | Qt 6 Widgets |
| Registro do Windows | `QSettings` ou arquivos na pasta de configuração |
| `%APPDATA%\Notepad++\plugins\Config` | `~/.config/quill/plugins/Config` |
| ID do buffer = identificador interno | ID do buffer = índice da aba |
| `NPPM_GETENABLETHEMETEXTUREFUNC_DEPRECATED` | devolve uma função que não faz nada |
| `NPPM_DESTROYSCINTILLAHANDLE_DEPRECATED`, `NPPM_ALLOCATESUPPORTED_DEPRECATED` | respondem `TRUE`, como no Notepad++ atual |

Passos para portar um plugin:

1. Troque `windows.h` e `Notepad_plus_msgs.h`/`PluginInterface.h` do Notepad++ pelos do SDK (`QuillPluginKit.h`).
2. Mantenha a lógica que usa `SendMessage`, `NPPM_*` e `SCI_*`.
3. Troque textos `TCHAR`/`wstring` por UTF-8 onde falar com o Scintilla.
4. Reescreva janelas e diálogos em Qt.
5. Troque o registro do Windows por `QSettings`.
6. Compile com CMake (seção 3), exporte a versão da API e teste.

## 13. Versão da API

`QUILL_SDK_API_VERSION` (em `QuillSdkVersion.h`) é um inteiro. O host só aceita plugins compilados com o **mesmo** número. Ele sobe quando uma mudança quebra plugins existentes: assinatura, valor de mensagem ou comportamento do qual um plugin dependa. Recompile o plugin com o SDK novo quando o número mudar.

## 14. Problemas comuns

| Sintoma | Causa provável |
|---|---|
| O plugin não aparece | `.so` fora das pastas da seção 9, versão da API diferente (olhe o `stderr`), falta algum export obrigatório, ou o plugin está desativado |
| `undefined symbol` ao carregar | faltou ligar com `Qt6::Widgets`, ou o plugin foi feito com um Qt mais novo que o do sistema |
| Fecha ao abrir uma janela | `QDialog::exec()` dentro de `beNotified`; use um item de menu |
| Texto acentuado quebrado | misturou `wchar_t` com UTF-8; converta com `quill::wide_to_utf8` |
| Item de menu não responde | `_pFunc` nulo (só `-SEPARATOR-` pode ter `_pFunc` nulo) |
| Mensagem devolve 0 | o host não a trata para aquele caso; veja a descrição em `docs/MESSAGES.md` |
| Atalho não funciona | outro comando já usa a tecla; o Mapeador de atalhos avisa o conflito |

## 15. Índice das mensagens

Todas estão em `docs/MESSAGES.md`, agrupadas na ordem de `Notepad_plus_msgs.h`: arquivos e abas (`NPPM_GETCURRENTDOCINDEX`, `NPPM_ACTIVATEDOC`, `NPPM_SAVEALLFILES`, `NPPM_DOOPEN`...), sessão (`NPPM_SAVESESSION`, `NPPM_LOADSESSION`...), linguagem e codificação (`NPPM_GETBUFFERLANGTYPE`, `NPPM_SETBUFFERENCODING`...), menus e atalhos (`NPPM_MENUCOMMAND`, `NPPM_SETMENUITEMCHECK`, `NPPM_GETSHORTCUTBYCMDID`...), painéis (`NPPM_DMM*`), editores (`NPPM_CREATESCINTILLAHANDLE`, `NPPM_GETCURRENTSCINTILLA`...), reservas de recursos (`NPPM_ALLOCATECMDID`, `NPPM_ALLOCATEMARKER`, `NPPM_ALLOCATEINDICATOR`...), aparência (`NPPM_SETSMOOTHFONT`, `NPPM_GETDARKMODECOLORS`...) e todas as notificações `NPPN_*`. O `docs/UNSUPPORTED.md` lista o que o host não trata; hoje está vazio de pendências.
