# SDK de plugins do Quill para Linux

Plugins do Quill são bibliotecas compartilhadas (`.so`). A API segue a do Notepad++: os mesmos nomes de funções, mensagens (`NPPM_`, `NPPN_`) e comandos de menu (`IDM_`). Isso permite recompilar plugins de código aberto com poucas mudanças.

Diferenças em relação ao Windows:

- Plugins são `.so`, não `.dll`. DLLs do Windows não rodam no Quill.
- `wchar_t` tem 32 bits (UTF-32). Textos da API usam `wchar_t`. Para converter, use `quill::utf8_to_wide` e `quill::wide_to_utf8`.
- `SendMessage` é uma função que entrega a mensagem ao host. O código do plugin não muda.
- Antes de ser carregado, o plugin precisa exportar a versão da API. Se a versão não bater, o host recusa o plugin.

## Estrutura

```
include/        cabeçalhos da API (compatibilidade, mensagens, helpers)
examples/hello/ plugin de exemplo; copie a pasta para criar um plugin
tests/          host de teste e testes do SDK (sem o aplicativo)
support/        lista de mensagens que o host trata
docs/           MESSAGES.md e UNSUPPORTED.md (gerados por tools/make_docs.py)
tools/          gerador de documentação e empacotamento
licenses/       licenças de terceiros
```

## Escrever um plugin

1. Copie `examples/hello/` para uma nova pasta.
2. Troque `getName`, o item de menu e a lógica em `HelloPlugin.cpp`.
3. Mantenha `QUILL_DECLARE_API_VERSION()` no arquivo. Ele exporta a versão que o host confere.
4. Compile com CMake. O resultado é um `.so`.

Exemplo mínimo:

```cpp
#include "QuillPluginKit.h"

extern "C" QUILL_EXPORT void setInfo(NppData data) { /* guarde os handles */ }
extern "C" QUILL_EXPORT const wchar_t* getName() { return L"Meu plugin"; }
// ... demais exports: veja examples/hello/HelloPlugin.cpp
QUILL_DECLARE_API_VERSION()
```

## Mensagens

- Lista completa com assinatura, descrição e exemplo: `docs/MESSAGES.md`.
- Mensagens que ainda não funcionam, com o motivo: `docs/UNSUPPORTED.md`.

Uma mensagem não suportada devolve `0` ao plugin, e o host registra um aviso com o nome dela.

## Versão da API

`include/QuillSdkVersion.h` define `QUILL_SDK_API_VERSION`. Aumente esse número em qualquer mudança incompatível. O host recusa plugins com número diferente.

## Testes

```sh
cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure
```

Os testes usam o host de teste (`tests/host/MockHost.cpp`), que carrega o plugin, confere o menu e a notificação, e verifica a recusa de versões erradas. Quando o aplicativo existir, o mesmo teste passa a rodar nele.

## Pacote

```sh
sh tools/package.sh   # gera dist/quill-sdk-<versão>.tar.gz
```

## Licenças

O SDK é GPL-3.0. Os cabeçalhos da API são do Notepad++ (GPL-3.0) e do Scintilla. Veja `../NOTICE.md`.

## Portar um plugin do Notepad++ para Linux

1. Mantenha a lógica do plugin. Troque `windows.h` por `QuillPluginKit.h`.
2. `SendMessage` e `MessageBox` funcionam como no Windows. O SDK repassa as chamadas ao host.
3. Reescreva o que é exclusivo do Windows: `DllMain`, janelas e diálogos (`CreateWindow`, `DialogBox`) e o registro do sistema.
4. Painéis e diálogos dependem do toolkit de interface, que ainda não foi escolhido (`docs/PARITY.md`, seção 22). Plugins com painel não estão prontos para Linux.
5. Atalhos: `_isCtrl` corresponde a Ctrl e `_isAlt` a Alt.
6. Compile com CMake, como no exemplo. O resultado é um `.so`.
7. Pasta de plugins do usuário: ainda não definida pelo aplicativo. Proposta: `~/.local/share/quill/plugins/`.

## O que ainda falta

- Escolha do toolkit de interface (Qt 6 ou GTK 4).
- Aplicativo Linux com host real. O host de teste não abre janelas.
- Painéis e itens de interface (`NPPM_DMM*`, menus, barra de ferramentas).
- Plugins de exemplo mais completos.
