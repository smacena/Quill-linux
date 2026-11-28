# Quill para Linux

Editor de texto e código para Linux com o comportamento do Notepad++: abas, duas vistas, Localizar com regex (motor do Notepad++), realce de 90 linguagens, linguagens definidas pelo usuário, macros, lista de funções, mapa do documento, sessões, plugins e tradução da interface para os idiomas do Notepad++.

## Baixar e usar

Na página de releases do repositório:

- **AppImage**: roda em qualquer Linux atual, sem instalar. `chmod +x Quill-*.AppImage && ./Quill-*.AppImage`
  Ele traz o Qt e os plugins dentro de si; do sistema usa só a pilha gráfica e de fontes que todo desktop tem
  (EGL/GL, X11/xcb, fontconfig, freetype, harfbuzz). Num servidor sem ambiente gráfico, instale esses pacotes antes.
- **.deb**: Ubuntu 22.04 ou mais novo (`sudo apt install ./quill-*.deb`).
- **.tar.gz**: instalação manual. `packaging/install-user.sh` instala para o usuário, sem root.
- **quill-sdk**: SDK para escrever plugins (manual em `sdk/docs/MANUAL.md`).

## Estrutura

- `app/`: o aplicativo (Qt 6 e Scintilla), com temas, listas de funções, APIs, idiomas e UDLs do Notepad++.
- `plugins/`: 12 plugins que acompanham o Quill (MIME Tools, Converter, NppExport, JSON Viewer, XML Tools, Hex Editor, Compare, Spell Check, NppExec, Explorer, Markdown Viewer, FTP).
- `sdk/`: SDK de plugins (cabeçalhos, exemplo, testes e o manual completo).
- `docs/PARITY.md`: lista de recursos do Notepad++ com o estado de cada um. `docs/AUDITORIA.md`: conferências feitas contra o código do Notepad++.
- `packaging/`: AppImage, `.desktop`, ícones e instalador do usuário.
- `NOTICE.md`: avisos de licença de terceiros.

## Compilar e testar

```sh
sudo apt install cmake g++ pkg-config qt6-base-dev libqt6core5compat6-dev libgl-dev libegl-dev libboost-regex-dev libuchardet-dev libpugixml-dev
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j
ctest --test-dir build --output-on-failure      # autoteste: build/app/quill --selftest
```

Opcionais: `hunspell` (plugin de ortografia), `curl` (FTP e catálogo de plugins), `xsltproc` e `xmllint` (XSLT e validação no XML Tools).

## Licença

GNU GPL v3. Veja `LICENSE`.
