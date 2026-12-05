# Defeitos achados pelo dono no uso real

Fonte de entrada do `docs/COBERTURA.md` (seção 7). Cada linha que começa com `- ` é lida pelo gerador e conta como
1 item de código (o defeito) e 1 item de teste (o teste que faltou para pegá-lo). Não é uma segunda lista: o que vale é o
COBERTURA. Quando o defeito for corrigido e tiver teste permanente, troque `- ` por `- [corrigido] ` (deixa de contar).
Resultado esperado de cada correção vem do código do Notepad++, citado.

- [corrigido] Arrastar um arquivo da pasta para o Quill não abre o arquivo (provável: o editor consome o evento antes da janela; `MainWindowTools.cpp` dropEvent). Falta teste que simule o soltar.
- [corrigido] Compare: depois de comparar, os dois documentos não ficam lado a lado, um em cada painel (o destaque das linhas e a contagem funcionam). Conferir o comportamento do Compare original.
- [corrigido] Menu Language: "Normal text" aparece duas vezes e o clique não faz nada. Falta teste de que cada item do menu aparece uma vez e de que clicar muda a linguagem.
- [corrigido] Teste de plugins pelo resultado: cada comando de cada plugin (Compare, FTP/SFTP e os demais de `plugins/`) muda algo observável; cada comando aparece uma vez no menu Plugins.
- [corrigido] Idioma Português do Brasil com palavras em inglês: submenu "More" (`NppMenu.cpp`), "More options" e outros textos das Preferências sem tradução. Falta teste que abra menus, diálogos e Preferências em pt-BR e liste o que ficou em inglês.
- [corrigido] Ao abrir um arquivo, a linguagem dele não fica marcada (tique) no menu Language.
- [corrigido] Ao abrir um arquivo `.js`, ele aparece como texto simples sem cores; só ganha as cores ao escolher JavaScript no menu. Todo tipo de arquivo tem que abrir com a linguagem e as cores do seu formato (conferir a detecção por extensão no Notepad++).
