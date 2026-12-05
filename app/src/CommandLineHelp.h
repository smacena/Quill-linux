// Texto de ajuda da linha de comando: o mesmo para `quill -options` e para a janela Ajuda > Argumentos da linha de comando.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

inline const char* commandLineHelpText() {
    return "Uso: quill [opções] [arquivos ou pastas]\n  -nosession            não restaura a sessão\n  -ro                   abre os arquivos somente leitura\n  -r                    expande pastas e curingas\n  -nLINHA -cCOLUNA      posiciona o cursor\n  -noPlugin             não carrega plugins\n  -multiInst            nova janela por execução\n  -alwaysOnTop          janela sempre no topo\n  -notabbar             esconde a barra de abas\n  -systemtray           mostra o ícone na bandeja\n  -fullReadOnly         tudo somente leitura\n  -fullReadOnlySavingForbidden  proíbe salvar\n  -monitor              modo de monitoramento\n  -titleAdd=TEXTO       acrescenta texto ao título\n  -openSession ARQUIVO  abre uma sessão\n  -udl=NOME             linguagem definida pelo usuário\n  -pluginMessage=TEXTO  mensagem para os plugins\n  -settingsDir PASTA    pasta de configurações (portátil)\n  -export=functionList -outFilePath=ARQUIVO\n  -quickPrint           imprime e sai\n  -qt=TEXTO -qf=ARQUIVO -qSpeed=1..3  digitação automática\n  -z ARGUMENTO          ignora o argumento seguinte\n  -loadingTime          mostra o tempo de carregamento\n  -v                    mostra a versão\n  -options              mostra esta lista\n";
}
