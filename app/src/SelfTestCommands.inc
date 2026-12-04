// Resultado de cada comando de menu, não só "não quebrou": tabela de entrada -> saída esperada.
// Incluído por SelfTest.cpp. Cada caso dispara a ação pelo IDM_ do Notepad++, como quem clica no
// menu, e compara o texto (ou o estado) com o que o Notepad++ produz para a mesma entrada.
//
// SPDX-License-Identifier: GPL-3.0-or-later

namespace {

struct CasoTexto {
    int idm;
    const char* nome;
    const char* antes;
    int selIni;          // -1: sem seleção, cursor no início
    int selFim;
    const char* depois;
    int langIdm;         // 0: sem linguagem; senão dispara este comando antes (comentários precisam)
};

// Texto de uma linha só, seleção inteira, para os comandos de caixa.
#define SEL_TUDO 0, -2   // -2: até o fim do documento

const CasoTexto kCasosTexto[] = {
    // --- Caixa (Edit > Convert Case) ---
    {IDM_EDIT_UPPERCASE, "comando: MAIÚSCULAS", "hello world", SEL_TUDO, "HELLO WORLD", 0},
    {IDM_EDIT_LOWERCASE, "comando: minúsculas", "HELLO WORLD", SEL_TUDO, "hello world", 0},
    {IDM_EDIT_PROPERCASE_FORCE, "comando: Cada Palavra (forçado)", "hELLO wORLD", SEL_TUDO, "Hello World", 0},
    {IDM_EDIT_PROPERCASE_BLEND, "comando: Cada Palavra (mistura)", "hELLO wORLD", SEL_TUDO, "HELLO WORLD", 0},
    {IDM_EDIT_SENTENCECASE_FORCE, "comando: Frase (forçado)", "hello world. bye now", SEL_TUDO, "Hello world. Bye now", 0},
    {IDM_EDIT_SENTENCECASE_BLEND, "comando: Frase (mistura)", "hELLO world. bye now", SEL_TUDO, "HELLO world. Bye now", 0},
    {IDM_EDIT_INVERTCASE, "comando: inverte a caixa", "Hello World", SEL_TUDO, "hELLO wORLD", 0},

    // --- Linhas (Edit > Line Operations) ---
    {IDM_EDIT_DUP_LINE, "comando: duplica a linha", "a\nb\n", -1, -1, "a\na\nb\n", 0},
    {IDM_EDIT_REMOVE_ANY_DUP_LINES, "comando: remove linhas repetidas", "a\nb\na\n", -1, -1, "a\nb\n", 0},
    {IDM_EDIT_REMOVE_CONSECUTIVE_DUP_LINES, "comando: remove repetidas seguidas", "a\na\nb\na\n", -1, -1, "a\nb\na\n", 0},
    {IDM_EDIT_LINE_DOWN, "comando: move a linha para baixo", "a\nb\n", -1, -1, "b\na\n", 0},
    {IDM_EDIT_REMOVEEMPTYLINES, "comando: remove linhas vazias", "a\n\nb\n", -1, -1, "a\nb", 0},
    {IDM_EDIT_REMOVEEMPTYLINESWITHBLANK, "comando: remove linhas vazias (com espaços)", "a\n   \nb\n", -1, -1, "a\nb", 0},
    {IDM_EDIT_BLANKLINEBELOWCURRENT, "comando: linha em branco abaixo", "a\nb\n", -1, -1, "a\n\nb\n", 0},

    // --- Ordenação (Edit > Line Operations > Sort) ---
    {IDM_EDIT_SORTLINES_REVERSE_ORDER, "comando: inverte a ordem das linhas", "a\nb\nc", -1, -1, "c\nb\na", 0},
    {IDM_EDIT_SORTLINES_LEXICOGRAPHIC_ASCENDING, "comando: ordena A-Z", "b\nA\na", -1, -1, "A\na\nb", 0},
    {IDM_EDIT_SORTLINES_LEXICOGRAPHIC_DESCENDING, "comando: ordena Z-A", "A\na\nb", -1, -1, "b\na\nA", 0},
    {IDM_EDIT_SORTLINES_INTEGER_ASCENDING, "comando: ordena por inteiro, crescente", "10\n2\n1", -1, -1, "1\n2\n10", 0},
    {IDM_EDIT_SORTLINES_INTEGER_DESCENDING, "comando: ordena por inteiro, decrescente", "1\n2\n10", -1, -1, "10\n2\n1", 0},
    {IDM_EDIT_SORTLINES_DECIMALDOT_ASCENDING, "comando: ordena por decimal com ponto", "1.5\n1.25\n10.1", -1, -1, "1.25\n1.5\n10.1", 0},
    {IDM_EDIT_SORTLINES_DECIMALCOMMA_ASCENDING, "comando: ordena por decimal com vírgula", "1,5\n1,25\n10,1", -1, -1, "1,25\n1,5\n10,1", 0},
    {IDM_EDIT_SORTLINES_LENGTH_ASCENDING, "comando: ordena por tamanho, crescente", "ccc\na\nbb", -1, -1, "a\nbb\nccc", 0},
    {IDM_EDIT_SORTLINES_LENGTH_DESCENDING, "comando: ordena por tamanho, decrescente", "a\nbb\nccc", -1, -1, "ccc\nbb\na", 0},
    {IDM_EDIT_SORTLINES_LOCALE_ASCENDING, "comando: ordena pelo idioma do sistema", "b\na", -1, -1, "a\nb", 0},

    // --- Espaços em branco (Edit > Blank Operations) ---
    {IDM_EDIT_TRIMTRAILING, "comando: corta espaços do fim", "a  \nb\t\n", -1, -1, "a\nb\n", 0},
    {IDM_EDIT_TRIMLINEHEAD, "comando: corta espaços do começo", "  a\n\tb\n", -1, -1, "a\nb\n", 0},
    {IDM_EDIT_TRIM_BOTH, "comando: corta espaços das duas pontas", "  a  \n\tb\t\n", -1, -1, "a\nb\n", 0},

    // --- Fim de linha (Edit > EOL Conversion) ---
    {IDM_FORMAT_TOUNIX, "comando: converte para fim de linha Unix", "a\r\nb\r\n", -1, -1, "a\nb\n", 0},
    {IDM_FORMAT_TODOS, "comando: converte para fim de linha Windows", "a\nb\n", -1, -1, "a\r\nb\r\n", 0},
    {IDM_FORMAT_TOMAC, "comando: converte para fim de linha Mac", "a\nb\n", -1, -1, "a\rb\r", 0},
    // No Notepad++ a última linha vazia do documento também entra na ordenação (ScintillaEditView::sortLines
    // não descarta a linha vazia quando a ordenação é do documento inteiro): ela vai para o topo.
    {IDM_EDIT_SORTLINES_LEXICOGRAPHIC_ASCENDING, "comando: ordena A-Z com linha vazia no fim, como o original",
     "b\na\n", -1, -1, "\na\nb", 0},

    // --- Indentação e tabulação ---
    {IDM_EDIT_INS_TAB, "comando: aumenta a indentação", "a\nb\n", 0, -2, "\ta\n\tb\n", 0},
    {IDM_EDIT_RMV_TAB, "comando: diminui a indentação", "\ta\n\tb\n", 0, -2, "a\nb\n", 0},
    {IDM_EDIT_TAB2SW, "comando: tabulação para espaços", "\ta\n", -1, -1, "    a\n", 0},
    {IDM_EDIT_SW2TAB_ALL, "comando: espaços para tabulação (todos)", "    a    b\n", -1, -1, "\ta\t b\n", 0},
    {IDM_EDIT_SW2TAB_LEADING, "comando: espaços para tabulação (só do começo)", "    a    b\n", -1, -1, "\ta    b\n", 0},

    // --- Mais linhas ---
    {IDM_EDIT_LINE_UP, "comando: move a linha para cima", "a\nb\n", 2, 2, "b\na\n", 0},
    {IDM_EDIT_BLANKLINEABOVECURRENT, "comando: linha em branco acima", "a\nb\n", 2, 2, "a\n\nb\n", 0},
    {IDM_EDIT_TRANSPOSE_LINE, "comando: troca a linha com a de cima", "a\nb\n", 2, 2, "b\na\n", 0},
    {IDM_EDIT_JOIN_LINES, "comando: junta as linhas selecionadas", "a\nb\nc\n", 0, 4, "a b\nc\n", 0},

    // --- Resto da ordenação ---
    {IDM_EDIT_SORTLINES_LEXICO_CASE_INSENS_ASCENDING, "comando: ordena A-Z sem diferenciar caixa", "b\nA\na", -1, -1, "A\na\nb", 0},
    {IDM_EDIT_SORTLINES_LEXICO_CASE_INSENS_DESCENDING, "comando: ordena Z-A sem diferenciar caixa", "A\na\nb", -1, -1, "b\nA\na", 0},
    {IDM_EDIT_SORTLINES_LOCALE_DESCENDING, "comando: ordena pelo idioma, decrescente", "a\nb", -1, -1, "b\na", 0},
    {IDM_EDIT_SORTLINES_DECIMALDOT_DESCENDING, "comando: ordena por decimal com ponto, decrescente", "1.25\n1.5\n10.1", -1, -1, "10.1\n1.5\n1.25", 0},
    {IDM_EDIT_SORTLINES_DECIMALCOMMA_DESCENDING, "comando: ordena por decimal com vírgula, decrescente", "1,25\n1,5\n10,1", -1, -1, "10,1\n1,5\n1,25", 0},

    // --- Comentários (precisam de linguagem) ---
    {IDM_EDIT_BLOCK_COMMENT_SET, "comando: comenta a linha", "int a;\n", 0, 6, "// int a;\n", IDM_LANG_C},
    {IDM_EDIT_BLOCK_UNCOMMENT, "comando: descomenta a linha", "// int a;\n", 0, 9, "int a;\n", IDM_LANG_C},
    {IDM_EDIT_STREAM_COMMENT, "comando: comenta o trecho", "int a;\n", 0, 6, "/* int a; */\n", IDM_LANG_C},
    {IDM_EDIT_STREAM_UNCOMMENT, "comando: descomenta o trecho", "/* int a; */\n", 0, 12, "int a;\n", IDM_LANG_C},
    {IDM_EDIT_BLOCK_COMMENT, "comando: liga e desliga o comentário de linha", "int a;\n", 0, 6, "// int a;\n", IDM_LANG_C},

    // --- Bloco 3: edição. Esperado do código do Notepad++ (PowerEditor/src/NppCommands.cpp). ---
    // IDM_EDIT_EOL2WS -> Notepad_plus::eol2ws(): sem seleção, SCI_TARGETWHOLEDOCUMENT + SCI_LINESJOIN (fim de linha vira espaço).
    {IDM_EDIT_EOL2WS, "comando: fim de linha vira espaço", "a\nb\nc", -1, -1, "a b c", 0},
    // IDM_EDIT_TRIMALL -> doTrim(lineBoth) e depois eol2ws() (sem seleção: documento inteiro).
    {IDM_EDIT_TRIMALL, "comando: corta as pontas e junta as linhas", "  a  \n  b  ", -1, -1, "a b", 0},
    // IDM_EDIT_REDACT_SELECTION: cada caractere selecionado (SCI_COUNTCHARACTERS) vira U+2588 em UTF-8; \r e \n ficam.
    {IDM_EDIT_REDACT_SELECTION, "comando: tarja a seleção", "secret", SEL_TUDO, "\xE2\x96\x88\xE2\x96\x88\xE2\x96\x88\xE2\x96\x88\xE2\x96\x88\xE2\x96\x88", 0},
    {IDM_EDIT_REDACT_SELECTION, "comando: tarja conta caracteres, não bytes", "a\xC3\xA7\xC3\xA3o", SEL_TUDO, "\xE2\x96\x88\xE2\x96\x88\xE2\x96\x88\xE2\x96\x88", 0},
    {IDM_EDIT_REDACT_SELECTION, "comando: tarja preserva as quebras de linha", "ab\ncd", SEL_TUDO, "\xE2\x96\x88\xE2\x96\x88\n\xE2\x96\x88\xE2\x96\x88", 0},
    // IDM_EDIT_CUT -> SCI_CUT: a seleção sai do texto.
    {IDM_EDIT_CUT, "comando: recortar tira a seleção do texto", "abcdef", 0, 3, "def", 0},
};

// --- Bloco 4: menu Codificação (Encode in). Esperado do código do Notepad++: NppCommands.cpp (IDM_FORMAT_*) chama
// Buffer::setEncoding() / setUnicodeMode() (Buffer.cpp); num documento sem arquivo, só muda a codificação em que será
// salvo, sem tocar no texto. Nota: IDM_FORMAT_UTF_8 (45005) é "UTF-8-BOM" e IDM_FORMAT_AS_UTF_8 (45008) é "UTF-8" sem BOM.
struct CasoCodificacao {
    int idm;
    const char* nome;
    const char* iconv;   // nome da codificação do documento depois do comando
    bool bom;
};

const CasoCodificacao kCasosCodificacao[] = {
    {IDM_FORMAT_WIN_1250, "comando: Codificação Win 1250", "WINDOWS-1250", false},
    {IDM_FORMAT_WIN_1251, "comando: Codificação Win 1251", "WINDOWS-1251", false},
    {IDM_FORMAT_WIN_1252, "comando: Codificação Win 1252", "WINDOWS-1252", false},
    {IDM_FORMAT_WIN_1253, "comando: Codificação Win 1253", "WINDOWS-1253", false},
    {IDM_FORMAT_WIN_1254, "comando: Codificação Win 1254", "WINDOWS-1254", false},
    {IDM_FORMAT_WIN_1255, "comando: Codificação Win 1255", "WINDOWS-1255", false},
    {IDM_FORMAT_WIN_1256, "comando: Codificação Win 1256", "WINDOWS-1256", false},
    {IDM_FORMAT_WIN_1257, "comando: Codificação Win 1257", "WINDOWS-1257", false},
    {IDM_FORMAT_WIN_1258, "comando: Codificação Win 1258", "WINDOWS-1258", false},
    {IDM_FORMAT_ISO_8859_2, "comando: Codificação Iso 8859 2", "ISO-8859-2", false},
    {IDM_FORMAT_ISO_8859_5, "comando: Codificação Iso 8859 5", "ISO-8859-5", false},
    {IDM_FORMAT_ISO_8859_7, "comando: Codificação Iso 8859 7", "ISO-8859-7", false},
    {IDM_FORMAT_DOS_437, "comando: Codificação Dos 437", "CP437", false},
    {IDM_FORMAT_DOS_850, "comando: Codificação Dos 850", "CP850", false},
    {IDM_FORMAT_DOS_852, "comando: Codificação Dos 852", "CP852", false},
    {IDM_FORMAT_DOS_866, "comando: Codificação Dos 866", "CP866", false},
    {IDM_FORMAT_BIG5, "comando: Codificação Big5", "BIG5", false},
    {IDM_FORMAT_GB2312, "comando: Codificação Gb2312", "GB2312", false},
    {IDM_FORMAT_SHIFT_JIS, "comando: Codificação Shift Jis", "SHIFT_JIS", false},
    {IDM_FORMAT_EUC_KR, "comando: Codificação Euc Kr", "EUC-KR", false},
    {IDM_FORMAT_KOREAN_WIN, "comando: Codificação Korean Win", "CP949", false},
    {IDM_FORMAT_TIS_620, "comando: Codificação Tis 620", "TIS-620", false},
    {IDM_FORMAT_KOI8R_CYRILLIC, "comando: Codificação Koi8R Cyrillic", "KOI8-R", false},
    {IDM_FORMAT_KOI8U_CYRILLIC, "comando: Codificação Koi8U Cyrillic", "KOI8-U", false},
    {IDM_FORMAT_MAC_CYRILLIC, "comando: Codificação Mac Cyrillic", "MACCYRILLIC", false},
    {IDM_FORMAT_UTF_8, "comando: Codificação Utf 8", "UTF-8", true},
    {IDM_FORMAT_AS_UTF_8, "comando: Codificação As Utf 8", "UTF-8", false},
    {IDM_FORMAT_UTF_16LE, "comando: Codificação Utf 16Le", "UTF-16LE", true},
    {IDM_FORMAT_UTF_16BE, "comando: Codificação Utf 16Be", "UTF-16BE", true},
    {IDM_FORMAT_ANSI, "comando: Codificação Ansi", "WINDOWS-1252", false},
    {IDM_FORMAT_ISO_8859_1, "comando: Codificação ISO_8859_1", "ISO-8859-1", false},
    {IDM_FORMAT_ISO_8859_3, "comando: Codificação ISO_8859_3", "ISO-8859-3", false},
    {IDM_FORMAT_ISO_8859_4, "comando: Codificação ISO_8859_4", "ISO-8859-4", false},
    {IDM_FORMAT_ISO_8859_6, "comando: Codificação ISO_8859_6", "ISO-8859-6", false},
    {IDM_FORMAT_ISO_8859_8, "comando: Codificação ISO_8859_8", "ISO-8859-8", false},
    {IDM_FORMAT_ISO_8859_9, "comando: Codificação ISO_8859_9", "ISO-8859-9", false},
    {IDM_FORMAT_ISO_8859_13, "comando: Codificação ISO_8859_13", "ISO-8859-13", false},
    {IDM_FORMAT_ISO_8859_14, "comando: Codificação ISO_8859_14", "ISO-8859-14", false},
    {IDM_FORMAT_ISO_8859_15, "comando: Codificação ISO_8859_15", "ISO-8859-15", false},
    {IDM_FORMAT_DOS_720, "comando: Codificação DOS_720", "CP720", false},
    {IDM_FORMAT_DOS_737, "comando: Codificação DOS_737", "CP737", false},
    {IDM_FORMAT_DOS_775, "comando: Codificação DOS_775", "CP775", false},
    {IDM_FORMAT_DOS_855, "comando: Codificação DOS_855", "CP855", false},
    {IDM_FORMAT_DOS_857, "comando: Codificação DOS_857", "CP857", false},
    {IDM_FORMAT_DOS_858, "comando: Codificação DOS_858", "CP858", false},
    {IDM_FORMAT_DOS_860, "comando: Codificação DOS_860", "CP860", false},
    {IDM_FORMAT_DOS_861, "comando: Codificação DOS_861", "CP861", false},
    {IDM_FORMAT_DOS_862, "comando: Codificação DOS_862", "CP862", false},
    {IDM_FORMAT_DOS_863, "comando: Codificação DOS_863", "CP863", false},
    {IDM_FORMAT_DOS_865, "comando: Codificação DOS_865", "CP865", false},
    {IDM_FORMAT_DOS_869, "comando: Codificação DOS_869", "CP869", false},
    {IDM_FORMAT_CONV2_UTF_8, "comando: Converter para UTF-8-BOM (45011)", "UTF-8", true},
    {IDM_FORMAT_CONV2_AS_UTF_8, "comando: Converter para UTF-8 sem BOM (45010)", "UTF-8", false},
    {IDM_FORMAT_CONV2_UTF_16LE, "comando: Codificação CONV2_UTF_16LE", "UTF-16LE", true},
    {IDM_FORMAT_CONV2_UTF_16BE, "comando: Codificação CONV2_UTF_16BE", "UTF-16BE", true},
    {IDM_FORMAT_CONV2_ANSI, "comando: Codificação CONV2_ANSI", "WINDOWS-1252", false},
};

#undef SEL_TUDO

}  // namespace
