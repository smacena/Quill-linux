# Plugins que acompanham o Quill

Cada pasta gera um plugin (`.so`), instalado em `share/quill/plugins`. O Quill também carrega os plugins de
`~/.local/share/quill/plugins` (a pasta do usuário vale mais).

| Plugin | O que faz | Origem |
| --- | --- | --- |
| MIME Tools (`mimetools`) | Base64, Quoted-printable, URL e SAML | Port do código GPL de https://github.com/npp-plugins/mimetools |
| Converter (`converter`) | ASCII e HEX, painel de conversão | Port do código GPL de https://github.com/npp-plugins/converter |
| NppExport (`nppexport`) | HTML e RTF com o realce, em arquivo ou na área de transferência | Equivalente, escrito para o Quill (referência: https://github.com/chcg/NPP_ExportPlugin) |
| JSON Viewer (`jsonviewer`) | Formatar, compactar, validar e árvore | Escrito para o Quill |
| XML Tools (`xmltools`) | Formatar, compactar, verificar, XPath | Escrito para o Quill (pugixml) |
| Hex Editor (`hexeditor`) | Despejo hexadecimal e volta | Escrito para o Quill |
| Compare (`compare`) | Diferenças por linha | Escrito para o Quill |
| Exec (`exec`) | Console e roteiros do shell | Equivalente simples do NppExec, escrito para o Quill |
| Explorer (`explorer`) | Árvore de arquivos | Escrito para o Quill (o Light Explorer original não tem licença: nada foi copiado) |
| Markdown Viewer (`markdown`) | Visualização e HTML | Escrito para o Quill |
| Spell Check (`spellcheck`) | Verificação ortográfica | Escrito para o Quill; usa o programa `hunspell` |
| FTP (`ftp`) | Abrir e salvar por FTP, FTPS e SFTP | Escrito para o Quill; usa o programa `curl` |

Os plugins são escritos para o Linux (Qt e `.so`), não aproveitam o código da versão para Mac.
`mimetools/` e `converter/` trazem a licença original (`LICENSE-*.txt`) dos autores do Notepad++.
