// Idioma da interface: português (Brasil) por dicionário, sobre o inglês do código.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Translations.h"

#include <QByteArray>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QXmlStreamReader>
#include <QSet>
#include <QMutex>
#include <QMutexLocker>
#include <QCoreApplication>
#include <algorithm>
#include <QHash>
#include <QLocale>
#include <QSettings>
#include <QString>
#include <QTranslator>

// Texto mostrado -> texto original em inglês, de tudo o que os tradutores já traduziram. O layout dos menus do Notepad++ procura os
// comandos pelo nome em inglês; com a interface traduzida, isto devolve o inglês de um texto de menu.
namespace {
QMutex& reverseLock() { static QMutex m; return m; }
QHash<QString, QStringList>& reverseMap() { static QHash<QString, QStringList> m; return m; }
void recordReverse(const QString& shown, const QString& source) {
    QString key = shown;
    key.remove('&');
    QString original = source;
    original.remove('&');
    key = key.trimmed();
    original = original.trimmed();
    if (key.isEmpty() || key == original) return;
    QMutexLocker lock(&reverseLock());
    QStringList& list = reverseMap()[key];
    if (!list.contains(original)) list << original;
}
}  // namespace

QStringList interfaceEnglishCandidates(const QString& shown) {
    QString key = shown;
    key.remove('&');
    key = key.trimmed();
    QMutexLocker lock(&reverseLock());
    const QStringList list = reverseMap().value(key);
    return list.isEmpty() ? QStringList{key} : list;
}

QString interfaceEnglish(const QString& shown, const QSet<QString>& known) {
    const QStringList list = interfaceEnglishCandidates(shown);
    for (const QString& c : list) if (known.contains(c)) return c;
    return list.first();
}

namespace {

struct Pair {
    const char* en;
    const char* pt;
};

const Pair kPortuguese[] = {
    {"%1 Generate", "%1 Gerar"},
    {"%1 Generate from File", "%1 Gerar a partir do arquivo"},
    {"%1 Generate into Clipboard", "%1 Gerar na área de transferência"},
    {"Generate %1 digest", "Gerar resumo %1"},
    {"Generate %1 digest from files", "Gerar resumo %1 de arquivos"},
    {"Treat each line as a separate string", "Tratar cada linha como um texto separado"},
    {"Choose files to generate %1...", "Escolher arquivos para gerar %1..."},
    {"%1 already uses this shortcut. Assign it anyway?", "%1 já usa este atalho. Atribuir mesmo assim?"},
    {"%1 occurrence(s) found.", "%1 ocorrência(s) encontrada(s)."},
    {"&Close", "&Fechar"},
    {"&Copy", "&Copiar"},
    {"&Don't Save", "&Não salvar"},
    {"&Edit", "&Editar"},
    {"&File", "&Arquivo"},
    {"&Find...", "&Localizar..."},
    {"&Go To...", "&Ir para..."},
    {"&Help", "&Ajuda"},
    {"&Language", "&Linguagem"},
    {"&Macro", "&Macro"},
    {"&New", "&Novo"},
    {"&Open...", "&Abrir..."},
    {"&Paste", "&Colar"},
    {"&Plugins", "&Plugins"},
    {"&Quit", "&Sair"},
    {"&Redo", "&Refazer"},
    {"&Replace...", "&Substituir..."},
    {"&Restore Default Zoom", "&Restaurar zoom padrão"},
    {"&Run", "&Executar"},
    {"&Save", "&Salvar"},
    {"&Search", "&Pesquisar"},
    {"&Settings", "&Configurações"},
    {"&Tools", "&Ferramentas"},
    {"&Undo", "&Desfazer"},
    {"&View", "E&xibir"},
    {"&Window", "&Janela"},
    {"ANSI Characters", "Caracteres ANSI"},
    {"About Quill", "Sobre o Quill"},
    {"Activate", "Ativar"},
    {"Align Wrapped Lines", "Alinhar linhas quebradas"},
    {"Always on Top", "Sempre no topo"},
    {"Assign", "Atribuir"},
    {"Autocomplete Word", "Autocompletar palavra"},
    {"Playback", "Reproduzir"},
    {"Hide the &menu bar (use Alt or F10 key to toggle)", "Ocultar a barra de &menus (Alt ou F10 a mostram)"},
    {"Hide the &status bar", "Ocultar a barra de &status"},
    {"Dialog font (needs a restart) - name:", "Fonte das janelas (precisa reiniciar) - nome:"},
    {"Dialog font size:", "Tamanho da fonte das janelas:"},
    {"Hide the tab bar", "Ocultar a barra de abas"},
    {"Vertical tab bar", "Barra de abas na vertical"},
    {"Reduce tab bar width", "Reduzir a largura da barra de abas"},
    {"Use monospaced font in Find dialog (needs a restart)", "Usar fonte monoespaçada na janela Localizar (precisa reiniciar)"},
    {"Save Currently Recorded Macro...", "Salvar o macro gravado..."},
    {"Run a Macro Multiple Times...", "Executar um macro várias vezes..."},
    {"Modify Shortcut/Delete Macro...", "Alterar o atalho ou apagar macro..."},
    {"Autocompletion", "Autocompletar"},
    {"Windows...", "Janelas..."},
    {"Windows", "Janelas"},
    {"Sort By", "Ordenar por"},
    {"Character Panel", "Painel de caracteres"},
    {"Activate", "Ativar"},
    {"Close window(s)", "Fechar janela(s)"},
    {"Sort tabs by name", "Ordenar as abas por nome"},
    {"Move/Clone Current Document", "Mover/Clonar o documento atual"},
    {"Move to Other View", "Mover para a outra vista"},
    {"Clone to Other View", "Clonar para a outra vista"},
    {"Move to New Instance", "Mover para uma nova instância"},
    {"Open in New Instance", "Abrir em uma nova instância"},
    {"Focus on Another View", "Focar a outra vista"},
    {"Switch Split Orientation", "Alternar a orientação da divisão"},
    {"External Languages", "Linguagens externas"},
    {"Open External Lexers Folder", "Abrir a pasta de lexers externos"},
    {"Default Browser", "Navegador padrão"},
    {"Set Quill as the Default Text Editor", "Tornar o Quill o editor de texto padrão"},
    {"Set Updater Proxy...", "Definir o proxy do verificador..."},
    {"Check for Updates", "Verificar atualizações"},
    {"You have the latest version.", "Você está com a versão mais recente."},
    {"Toggle Single Line Comment", "Alternar comentário de linha"},
    {"Single Line Comment", "Comentar linha"},
    {"Single Line Uncomment", "Descomentar linha"},
    {"Select All In-between {} [] or ()", "Selecionar tudo entre {} [] ou ()"},
    {"Select and Find Next", "Selecionar e localizar o próximo"},
    {"Select and Find Previous", "Selecionar e localizar o anterior"},
    {"Validate shortcuts.xml...", "Validar shortcuts.xml..."},
    {"Validate shortcuts.xml", "Validar shortcuts.xml"},
    {"Edit Popup ContextMenu", "Editar o menu de contexto"},
    {"The file is valid: %1 shortcut(s).", "O arquivo é válido: %1 atalho(s)."},
    {"Text editor", "Editor de texto"},
    {"Editing area of the document", "Área de edição do documento"},
    {"Toolbar", "Barra de ferramentas"},
    {"Import Shortcuts (shortcuts.xml)...", "Importar atalhos (shortcuts.xml)..."},
    {"Export Shortcuts (shortcuts.xml)...", "Exportar atalhos (shortcuts.xml)..."},
    {"Cloud", "Nuvem"},
    {"Browse...", "Procurar..."},
    {"Settings folder in the cloud (empty: keep the settings on this computer):", "Pasta das configurações na nuvem (vazia: manter as configurações neste computador):"},
    {"The settings are kept in this folder from the next start. Changes take effect the next time Quill starts.", "As configurações passam a ficar nesta pasta na próxima abertura. As mudanças valem na próxima vez que o Quill abrir."},
    {"Auto-indent:", "Indentação automática:"},
    {"Basic", "Básica"},
    {"Advanced", "Avançada"},
    {"Multi-instance", "Multi-instância"},
    {"Default (single instance): open files in the window that is already open", "Padrão (instância única): abre os arquivos na janela que já está aberta"},
    {"Always in multi-instance mode: every run opens its own window", "Sempre em multi-instância: cada execução abre a própria janela"},
    {"Open a session file in a new instance", "Abrir um arquivo de sessão em outra instância"},
    {"Replace in Files", "Substituir em arquivos"},
    {"Find All", "Localizar tudo"},
    {"Filters:", "Filtros:"},
    {"Directory:", "Pasta:"},
    {"In all sub-folders", "Em todas as subpastas"},
    {"In hidden folders", "Em pastas ocultas"},
    {"Stop", "Parar"},
    {"Style Configurator...", "Configurador de estilos..."},
    {"Style Configurator", "Configurador de estilos"},
    {"Select theme:", "Escolha o tema:"},
    {"Global Styles", "Estilos globais"},
    {"Foreground colour", "Cor do texto"},
    {"Background colour", "Cor do fundo"},
    {"Font name", "Nome da fonte"},
    {"Font size", "Tamanho da fonte"},
    {"Save && Close", "Salvar e fechar"},
    {"Plugins Admin...", "Gerenciador de plugins..."},
    {"Plugins Admin", "Gerenciador de plugins"},
    {"Installed", "Instalados"},
    {"Available", "Disponíveis"},
    {"Enable / Disable", "Ativar / Desativar"},
    {"Install from file...", "Instalar de um arquivo..."},
    {"Update the list", "Atualizar a lista"},
    {"Windows only (unavailable)", "Só para Windows (indisponível)"},
    {"Changes take effect the next time Quill starts.", "As mudanças valem na próxima vez que o Quill abrir."},
    {". matches newline", ". casa com quebra de linha"},
    {"Suggest language functions and keywords", "Sugerir funções e palavras-chave da linguagem"},
    {"Show function parameter hints", "Mostrar dica de parâmetros das funções"},
    {"Backup", "Backup"},
    {"Begin/End Select", "Início/fim da seleção"},
    {"Begin/End Select in Column Mode", "Início/fim da seleção em modo coluna"},
    {"Blank Line Above Current", "Linha em branco acima da atual"},
    {"Blank Line Below Current", "Linha em branco abaixo da atual"},
    {"Blank Operations", "Operações com linhas em branco"},
    {"Block Comment", "Comentário de bloco"},
    {"Block Uncomment", "Remover comentário de bloco"},
    {"Block comment end:", "Fim do comentário de bloco:"},
    {"Block comment start:", "Início do comentário de bloco:"},
    {"Case Insensitive Ascending", "Sem diferenciar maiúsculas, crescente"},
    {"Case Insensitive Descending", "Sem diferenciar maiúsculas, decrescente"},
    {"Change History", "Histórico de alterações"},
    {"Change Search Engine...", "Alterar mecanismo de busca..."},
    {"Characters that form a word:", "Caracteres que formam uma palavra:"},
    {"Characters: %1", "Caracteres: %1"},
    {"Words: %2", "Palavras: %2"},
    {"Lines: %3", "Linhas: %3"},
    {"Bytes (UTF-8): %4", "Bytes (UTF-8): %4"},
    {"Check for Updates...", "Verificar atualizações..."},
    {"Choose Folder...", "Escolher pasta..."},
    {"Chrome", "Chrome"},
    {"Clear All Bookmarks", "Limpar todos os marcadores"},
    {"Clear All Documents Read-Only", "Tirar somente leitura de todos os documentos"},
    {"Clear All Marks", "Limpar todas as marcas"},
    {"Clear Change History", "Limpar histórico de alterações"},
    {"Clear Recent Files", "Limpar arquivos recentes"},
    {"Clipboard History", "Histórico da área de transferência"},
    {"Close", "Fechar"},
    {"Close &All", "Fechar &todos"},
    {"Close All But Current", "Fechar todos, exceto o atual"},
    {"Close All But Pinned", "Fechar todos, exceto os fixados"},
    {"Close All Unchanged", "Fechar todos os não alterados"},
    {"Close All to the Left", "Fechar todos à esquerda"},
    {"Close All to the Right", "Fechar todos à direita"},
    {"Close HTML and XML tags when '>' is typed", "Fechar tags HTML e XML ao digitar '>'"},
    {"Close button on each tab", "Botão de fechar em cada aba"},
    {"Column (from 0):", "Coluna (a partir de 0):"},
    {"Column Editor", "Editor de colunas"},
    {"Column Editor...", "Editor de colunas..."},
    {"Command", "Comando"},
    {"Command:", "Comando:"},
    {"Command Line Arguments", "Argumentos da linha de comando"},
    {"Containing Folder as Workspace", "Pasta que contém o arquivo como workspace"},
    {"Convert Case To", "Converter maiúsculas e minúsculas para"},
    {"Convert to", "Converter para"},
    {"Copy", "Copiar"},
    {"Copy All File Names", "Copiar todos os nomes de arquivo"},
    {"Copy All File Paths", "Copiar todos os caminhos de arquivo"},
    {"Copy All Styles Text to Clipboard", "Copiar o texto de todos os estilos para a área de transferência"},
    {"Copy Marked Text (Find Mark Style) to Clipboard", "Copiar o texto marcado (estilo da busca) para a área de transferência"},
    {"Copy Binary", "Copiar binário"},
    {"Copy Bookmarked Lines", "Copiar linhas marcadas"},
    {"Copy Current File Name", "Copiar nome do arquivo atual"},
    {"Copy Current File Path", "Copiar caminho do arquivo atual"},
    {"Copy File Path", "Copiar caminho do arquivo"},
    {"Copy Link", "Copiar link"},
    {"Copy Style %1 Text to Clipboard", "Copiar o texto do estilo %1 para a área de transferência"},
    {"Copy to Clipboard", "Copiar para a área de transferência"},
    {"Count", "Contar"},
    {"Phrase not found", "Frase não encontrada"},
    {"Opening huge file warning", "Aviso de arquivo enorme"},
    {"Opening a huge file of 2GB+ could take several minutes.\nDo you want to open it?", "Abrir um arquivo enorme, de 2 GB ou mais, pode levar vários minutos.\nDeseja abri-lo?"},
    {"Reached end of page, continued from top", "Chegou ao fim da página, continuou do início"},
    {"Reached top of page, continued from bottom", "Chegou ao início da página, continuou do fim"},
    {"Cu&t", "Recor&tar"},
    {"Current Dir. Path", "Caminho da pasta atual"},
    {"Current Filename", "Nome do arquivo atual"},
    {"Current Full File Path", "Caminho completo do arquivo atual"},
    {"Current Line Highlighting", "Destaque da linha atual"},
    {"Cut", "Recortar"},
    {"Cut Binary", "Recortar binário"},
    {"Cut Bookmarked Lines", "Recortar linhas marcadas"},
    {"Dark Mode", "Modo escuro"},
    {"Dark colours for the interface (the editor colours come from the theme)", "Cores escuras na interface (as cores do editor vêm do tema)"},
    {"Debug Info", "Informações de depuração"},
    {"Decimal Comma Ascending", "Vírgula decimal, crescente"},
    {"Decimal Comma Descending", "Vírgula decimal, decrescente"},
    {"Decimal Dot Ascending", "Ponto decimal, crescente"},
    {"Decimal Dot Descending", "Ponto decimal, decrescente"},
    {"Decrease Indent", "Diminuir recuo"},
    {"Default Directory", "Pasta padrão"},
    {"Default Wrapped Lines Indent", "Recuo padrão das linhas quebradas"},
    {"Delete", "Apagar"},
    {"Delete (Move to Trash)", "Apagar (mover para a lixeira)"},
    {"Delete Bookmarked Lines", "Apagar linhas marcadas"},
    {"Delete Unmarked Lines", "Apagar linhas não marcadas"},
    {"Delimiter", "Delimitadores"},
    {"Disable highlighting for files larger than:", "Desativar destaques para arquivos maiores que:"},
    {"Distraction Free Mode", "Modo sem distrações"},
    {"Docking Manager", "Gerenciador de painéis"},
    {"Docking Manager...", "Gerenciador de painéis..."},
    {"Document Change Margin", "Margem de alterações do documento"},
    {"Document List", "Lista de documentos"},
    {"Document List: Close", "Lista de documentos: fechar"},
    {"Document List: Close Others", "Lista de documentos: fechar os outros"},
    {"Document List: Copy Selected Names", "Lista de documentos: copiar os nomes selecionados"},
    {"Document List: Copy Selected Paths", "Lista de documentos: copiar os caminhos selecionados"},
    {"Document Map", "Mapa do documento"},
    {"Double-Click to Close Tab", "Clique duplo fecha a aba"},
    {"Duplicate Current Line", "Duplicar linha atual"},
    {"Duplicate Lines", "Duplicar linhas"},
    {"EOL to Space", "Fim de linha para espaço"},
    {"Edge", "Régua"},
    {"Edge Line: None", "Régua: nenhuma"},
    {"Edge column:", "Coluna da régua:"},
    {"Edit", "Editar"},
    {"Editing", "Edição"},
    {"Empty: the default set", "Vazio: o conjunto padrão"},
    {"Encode in", "Codificar em"},
    {"Enlarge Toolbar Icons", "Aumentar ícones da barra"},
    {"Enlarge Toolbar Icons (Set 2)", "Aumentar ícones da barra (conjunto 2)"},
    {"Extended", "Estendida"},
    {"F&ormat", "For&matar"},
    {"File", "Arquivo"},
    {"File Browser", "Navegador de arquivos"},
    {"Fill the Find field with the selected text (one line)", "Preencher o campo de busca com o texto selecionado (uma linha)"},
    {"Find &Next", "Localizar &próximo"},
    {"Find &Previous", "Localizar &anterior"},
    {"Find / Replace", "Localizar e substituir"},
    {"Find Characters in Range", "Localizar caracteres em intervalo"},
    {"Find Characters in Range...", "Localizar caracteres em intervalo..."},
    {"Find Next", "Localizar próximo"},
    {"Find Previous", "Localizar anterior"},
    {"Find in Files", "Localizar em arquivos"},
    {"Find in Files...", "Localizar em arquivos..."},
    {"Find what:", "Localizar:"},
    {"Find:", "Localizar:"},
    {"Firefox", "Firefox"},
    {"Focus on Found Results", "Ir para os resultados encontrados"},
    {"Fold All", "Dobrar tudo"},
    {"Fold Current", "Dobrar atual"},
    {"Fold Current Line", "Dobrar a linha atual"},
    {"Fold Level %1", "Nível de dobra %1"},
    {"Fold Margin", "Margem de dobras"},
    {"Folder", "Pasta"},
    {"Folder Margin: %1", "Margem de pastas: %1"},
    {"Folder offered when opening files:", "Pasta sugerida ao abrir arquivos:"},
    {"Folding", "Dobras"},
    {"Format:", "Formato:"},
    {"Full Screen Toggle", "Alternar tela cheia"},
    {"Function Completion", "Completar nomes da linguagem"},
    {"Function List", "Lista de funções"},
    {"General", "Geral"},
    {"Go To", "Ir para"},
    {"Line", "Linha"},
    {"Offset", "Posição"},
    {"You are here:", "Você está em:"},
    {"You want to go:", "Você quer ir para:"},
    {"Not longer than:", "No máximo:"},
    {"Go", "Ir"},
    {"Go to &Matching Brace", "Ir para o parêntese &correspondente"},
    {"Go to Next Found", "Ir para o próximo encontrado"},
    {"Go to Next Mark (Default)", "Ir para a próxima marca (padrão)"},
    {"Go to Next Mark Style %1", "Ir para a próxima marca do estilo %1"},
    {"Go to Previous Found", "Ir para o encontrado anterior"},
    {"Go to Previous Mark (Default)", "Ir para a marca anterior (padrão)"},
    {"Go to Previous Mark Style %1", "Ir para a marca anterior do estilo %1"},
    {"Help", "Ajuda"},
    {"Hide Selected Lines", "Ocultar linhas selecionadas"},
    {"Hide Toolbar", "Ocultar barra de ferramentas"},
    {"Highlight matching braces", "Destacar parênteses correspondentes"},
    {"Highlight the occurrences of the selected word", "Destacar as ocorrências da palavra selecionada"},
    {"Highlighting", "Destaques"},
    {"Icon size:", "Tamanho dos ícones:"},
    {"Import Plugin", "Importar plugin"},
    {"Import Plugin...", "Importar plugin..."},
    {"Import Style Theme", "Importar tema de estilo"},
    {"Import Style Theme...", "Importar tema de estilo..."},
    {"Increase Indent", "Aumentar recuo"},
    {"Incremental Search", "Busca incremental"},
    {"Incremental Search Bar", "Barra de busca incremental"},
    {"Incremental search", "Busca incremental"},
    {"Indent", "Recuo"},
    {"Indent Guide", "Guia de recuo"},
    {"Indentation", "Recuo"},
    {"Indentation width:", "Largura do recuo:"},
    {"Insert Date Time", "Inserir data e hora"},
    {"Insert Date Time Customized...", "Inserir data e hora personalizada..."},
    {"Integer Ascending", "Inteiro, crescente"},
    {"Integer Descending", "Inteiro, decrescente"},
    {"Inverse Bookmark", "Inverter marcadores"},
    {"Invert Case", "Inverter maiúsculas e minúsculas"},
    {"Join Lines", "Juntar linhas"},
    {"Language", "Linguagem"},
    {"Leading Space to TAB", "Espaços iniciais para TAB"},
    {"Left to Right", "Esquerda para a direita"},
    {"Length Ascending", "Comprimento, crescente"},
    {"Length Descending", "Comprimento, decrescente"},
    {"Lexicographic Ascending", "Lexicográfico, crescente"},
    {"Lexicographic Descending", "Lexicográfico, decrescente"},
    {"Line Ending", "Fim de linha"},
    {"Line Ending and Tab Conversion", "Conversão de fim de linha e de tabulações"},
    {"Line Numbers", "Números de linha"},
    {"Line Operations", "Operações de linha"},
    {"Line ending of new documents:", "Fim de linha dos documentos novos:"},
    {"Line number:", "Número da linha:"},
    {"Ln : %1    Col : %2", "Ln: %1    Col: %2"},
    {"Load Session", "Carregar sessão"},
    {"Load Session...", "Carregar sessão..."},
    {"Locale Ascending", "Localidade, crescente"},
    {"Locale Descending", "Localidade, decrescente"},
    {"Lock Tab Bar", "Travar barra de abas"},
    {"Long Format", "Formato longo"},
    {"Macintosh (CR)", "Macintosh (CR)"},
    {"Margin, Border and Edge", "Margem, borda e régua"},
    {"Mark", "Marcar"},
    {"Mark All", "Marcar todas"},
    {"Mark Word with Style %1", "Marcar palavra com o estilo %1"},
    {"Mark...", "Marcar..."},
    {"Highlight all", "Realçar todas"},
    {"Match case", "Diferenciar maiúsculas"},
    {"Minimum characters before suggesting:", "Mínimo de caracteres antes de sugerir:"},
    {"Miscellaneous", "Diversos"},
    {"Monitoring (tail -f)", "Monitorar (tail -f)"},
    {"Move Line Down", "Mover linha para baixo"},
    {"Move Line Up", "Mover linha para cima"},
    {"Move Tab Backward", "Mover aba para trás"},
    {"Move Tab Forward", "Mover aba para frente"},
    {"Move to First Tab", "Mover para a primeira aba"},
    {"Multi-Select", "Seleção múltipla"},
    {"Multi-Select All", "Seleção múltipla: todas"},
    {"Multi-Select All (Match Case)", "Seleção múltipla: todas (diferenciar maiúsculas)"},
    {"Multi-Select All (Match Case, Whole Word)", "Seleção múltipla: todas (maiúsculas e palavra inteira)"},
    {"Multi-Select All (Whole Word)", "Seleção múltipla: todas (palavra inteira)"},
    {"Multi-Select Next", "Seleção múltipla: próxima"},
    {"Multi-Select Next (Match Case)", "Seleção múltipla: próxima (diferenciar maiúsculas)"},
    {"Multi-Select Next (Match Case, Whole Word)", "Seleção múltipla: próxima (maiúsculas e palavra inteira)"},
    {"Multi-Select Next (Whole Word)", "Seleção múltipla: próxima (palavra inteira)"},
    {"Multi-Select Skip", "Seleção múltipla: pular"},
    {"Multi-Select Undo", "Seleção múltipla: desfazer"},
    {"Never", "Nunca"},
    {"New Document", "Novo documento"},
    {"New and Paste", "Novo e colar"},
    {"Next Bookmark", "Próximo marcador"},
    {"Next Change", "Próxima alteração"},
    {"Next Tab", "Próxima aba"},
    {"No browser found (%1).", "Nenhum navegador encontrado (%1)."},
    {"No functions found (or no function list for this language).", "Nenhuma função encontrada (ou sem lista de funções para esta linguagem)."},
    {"No plugins loaded.", "Nenhum plugin carregado."},
    {"No terminal emulator was found.", "Nenhum emulador de terminal encontrado."},
    {"None", "Nenhum"},
    {"Normal", "Normal"},
    {"Off", "Desligado"},
    {"One per line: extension and language, for example: tpl html", "Uma por linha: extensão e linguagem, por exemplo: tpl html"},
    {"Online Support", "Suporte online"},
    {"Open", "Abrir"},
    {"Open All Recent Files", "Abrir todos os arquivos recentes"},
    {"Open Command Prompt Here", "Abrir prompt de comando aqui"},
    {"Open Containing Folder", "Abrir pasta do arquivo"},
    {"Open File...", "Abrir arquivo..."},
    {"Open Folder as Workspace", "Abrir pasta como workspace"},
    {"Open Plugins Folder", "Abrir pasta de plugins"},
    {"Open PowerShell Here", "Abrir PowerShell aqui"},
    {"Open Selected File to Edit", "Abrir o arquivo selecionado para editar"},
    {"Open Selected File's Folder", "Abrir a pasta do arquivo selecionado"},
    {"Open in Default Viewer", "Abrir no visualizador padrão"},
    {"Other View", "Segunda vista"},
    {"Paste", "Colar"},
    {"Paste Binary", "Colar binário"},
    {"Paste to Marked Lines", "Colar nas linhas marcadas"},
    {"Performance", "Desempenho"},
    {"Pin Tab", "Fixar aba"},
    {"Playback Recorded Macro", "Reproduzir macro gravada"},
    {"Plugin copied. Restart Quill to load it.", "Plugin copiado. Reinicie o Quill para carregá-lo."},
    {"Plugins", "Plugins"},
    {"Plugins (*.so)", "Plugins (*.so)"},
    {"Plugins Home", "Página dos plugins"},
    {"Plugins...", "Plugins..."},
    {"Post-It Mode", "Modo bloco de notas"},
    {"Preferences", "Preferências"},
    {"Sort", "Ordenar"},
    {"Sort functions (A to Z) by default", "Ordenar as funções (A a Z) por padrão"},
    {"Preferences...", "Preferências..."},
    {"Previous Bookmark", "Marcador anterior"},
    {"Previous Change", "Alteração anterior"},
    {"Previous Tab", "Aba anterior"},
    {"Print...", "Imprimir..."},
    {"Project Panel %1", "Painel de projeto %1"},
    {"Project Panel %1: %2", "Painel de projeto %1: %2"},
    {"Proper Case (blend)", "Iniciais maiúsculas (misto)"},
    {"Proper Case (force)", "Iniciais maiúsculas (forçado)"},
    {"Quill Project Page", "Página do projeto Quill"},
    {"Random Case", "Caixa aleatória"},
    {"Randomly", "Aleatoriamente"},
    {"Read-Only", "Somente leitura"},
    {"Recent Files", "Arquivos recentes"},
    {"Recent Files History", "Histórico de arquivos recentes"},
    {"Recent files to keep:", "Arquivos recentes a manter:"},
    {"Redo", "Refazer"},
    {"Reduce Tab Bar Width", "Reduzir a largura da barra de abas"},
    {"Reduce Toolbar Icons", "Reduzir ícones da barra"},
    {"Refresh Tab Bar", "Atualizar barra de abas"},
    {"Regular expression", "Expressão regular"},
    {"Reload from Disk", "Recarregar do disco"},
    {"Remember Last Session", "Lembrar a última sessão"},
    {"Remember last session", "Lembrar a última sessão"},
    {"Remove", "Remover"},
    {"Remove Consecutive Duplicate Lines", "Remover linhas duplicadas consecutivas"},
    {"Remove Duplicate Lines", "Remover linhas duplicadas"},
    {"Remove Empty Lines", "Remover linhas vazias"},
    {"Remove Empty Lines (Containing Blank)", "Remover linhas vazias (com espaços)"},
    {"Rename", "Renomear"},
    {"Rename...", "Renomear..."},
    {"Replace", "Substituir"},
    {"Replace All", "Substituir tudo"},
    {"Replace with:", "Substituir por:"},
    {"Restore Last Closed File", "Restaurar último arquivo fechado"},
    {"Restore Session from Backup", "Restaurar sessão do backup"},
    {"Reverse Order", "Ordem inversa"},
    {"Right to Left", "Direita para a esquerda"},
    {"Run", "Executar"},
    {"Run Macro", "Executar macro"},
    {"Run Macro Multiple Times...", "Executar macro várias vezes..."},
    {"Run...", "Executar..."},
    {"Save &As...", "Salvar &como..."},
    {"Save All", "Salvar tudo"},
    {"Save As", "Salvar como"},
    {"Save Current Macro", "Salvar macro atual"},
    {"Save Session As", "Salvar sessão como"},
    {"Save Session As...", "Salvar sessão como..."},
    {"Save a Copy As", "Salvar uma cópia como"},
    {"Save a Copy As...", "Salvar uma cópia como..."},
    {"Save a copy of unsaved documents every (seconds):", "Salvar cópia dos documentos não salvos a cada (segundos):"},
    {"Save changes to this document?", "Salvar as alterações deste documento?"},
    {"Save the file before viewing it in a browser.", "Salve o arquivo antes de vê-lo no navegador."},
    {"Saved: %1", "Salvo: %1"},
    {"Search Engine", "Mecanismo de busca"},
    {"Search engine:", "Mecanismo de busca:"},
    {"Search mode", "Modo de busca"},
    {"Search on Internet", "Pesquisar na internet"},
    {"Searching", "Pesquisa"},
    {"Select &All", "Selecionar &tudo"},
    {"Select All", "Selecionar tudo"},
    {"Select to Matching Brace", "Selecionar até o parêntese correspondente"},
    {"Sentence case (blend)", "Iniciais de frase (misto)"},
    {"Sentence case (force)", "Iniciais de frase (forçado)"},
    {"Set & Find Next", "Definir e localizar próximo"},
    {"Set & Find Previous", "Definir e localizar anterior"},
    {"Set All Documents Read-Only", "Definir todos os documentos como somente leitura"},
    {"Set Block Comment...", "Definir comentário de bloco..."},
    {"Short Format", "Formato curto"},
    {"Shortcut", "Atalho"},
    {"Shortcut Mapper", "Mapeador de atalhos"},
    {"Shortcut Mapper...", "Mapeador de atalhos..."},
    {"Show All Characters", "Mostrar todos os caracteres"},
    {"Show All Lines", "Mostrar todas as linhas"},
    {"Show Control Characters and Unicode EOL", "Mostrar caracteres de controle e fim de linha Unicode"},
    {"Show End of Line", "Mostrar fim de linha"},
    {"Show Non-Printing Characters", "Mostrar caracteres não imprimíveis"},
    {"Show Space and Tab", "Mostrar espaços e tabulações"},
    {"Show the status bar", "Mostrar a barra de status"},
    {"Show the toolbar", "Mostrar a barra de ferramentas"},
    {"Sort Lines", "Ordenar linhas"},
    {"Space to TAB (All)", "Espaços para TAB (todos)"},
    {"Split Lines", "Quebrar linhas longas"},
    {"Standard", "Padrão"},
    {"Standard Toolbar Icons", "Ícones padrão da barra"},
    {"Start Recording", "Iniciar gravação"},
    {"Stop Recording", "Parar gravação"},
    {"Stream Comment", "Comentário de fluxo"},
    {"Stream Uncomment", "Remover comentário de fluxo"},
    {"Style %1", "Estilo %1"},
    {"Style 1", "Estilo 1"},
    {"Style 2", "Estilo 2"},
    {"Style 3", "Estilo 3"},
    {"Style 4", "Estilo 4"},
    {"Style 5", "Estilo 5"},
    {"Style themes (*.xml)", "Temas de estilo (*.xml)"},
    {"Style:", "Estilo:"},
    {"Summary", "Resumo"},
    {"Summary...", "Resumo..."},
    {"Switch to Document List", "Ir para a lista de documentos"},
    {"Switch to File Browser", "Ir para o navegador de arquivos"},
    {"Switch to Function List", "Ir para a lista de funções"},
    {"Switch to First Tab", "Ir para a primeira aba"},
    {"Switch to Last Tab", "Ir para a última aba"},
    {"Switch to Other View", "Ir para a segunda vista"},
    {"Switch to Project Panel %1", "Ir para o painel de projeto %1"},
    {"Switch to Tab %1", "Ir para a aba %1"},
    {"Symbol Margin", "Margem de símbolos"},
    {"Synchronize Horizontal Scrolling", "Sincronizar rolagem horizontal"},
    {"Synchronize Vertical Scrolling", "Sincronizar rolagem vertical"},
    {"Synchronize Zoom", "Sincronizar zoom"},
    {"System Read-Only Toggle", "Alternar somente leitura do sistema"},
    {"System Tray Icon", "Ícone na bandeja do sistema"},
    {"TAB to Space", "TAB para espaços"},
    {"Tab Bar", "Barra de abas"},
    {"Tab Bar at Bottom", "Barra de abas embaixo"},
    {"Tab Close Button", "Botão de fechar aba"},
    {"Tab Colour", "Cor da aba"},
    {"Tab bar at bottom", "Barra de abas embaixo"},
    {"Tab width:", "Largura da tabulação:"},
    {"Task List", "Lista de tarefas"},
    {"Text to insert:", "Texto a inserir:"},
    {"The document is too large for the function list.", "O documento é grande demais para a lista de funções."},
    {"The file has unsaved changes. Discard them and reload?", "O arquivo tem alterações não salvas. Descartá-las e recarregar?"},
    {"The plugin could not be copied.", "Não foi possível copiar o plugin."},
    {"Themes", "Temas"},
    {"Times:", "Vezes:"},
    {"Toggle Bookmark", "Alternar marcador"},
    {"Toolbar", "Barra de ferramentas"},
    {"Transpose Line", "Trocar linha com a anterior"},
    {"Trim All Spaces", "Remover todos os espaços"},
    {"Trim Both", "Remover dos dois lados"},
    {"Trim Leading Space", "Remover espaços iniciais"},
    {"Trim Trailing Space", "Remover espaços finais"},
    {"UPPERCASE", "MAIÚSCULAS"},
    {"Undo", "Desfazer"},
    {"Unfold All", "Desdobrar tudo"},
    {"Unfold Current", "Desdobrar atual"},
    {"Unfold Current Line", "Desdobrar a linha atual"},
    {"Unfold Level %1", "Desdobrar nível %1"},
    {"Unmark All", "Desmarcar tudo"},
    {"Unpin Tab", "Desafixar aba"},
    {"Untitled %1", "Sem título %1"},
    {"Use tabs instead of spaces", "Usar tabulações em vez de espaços"},
    {"Vertical Tab Bar", "Barra de abas vertical"},
    {"View", "Exibir"},
    {"View Current File in", "Ver arquivo atual em"},
    {"Volatile Find Next", "Localizar próximo (volátil)"},
    {"Volatile Find Previous", "Localizar anterior (volátil)"},
    {"Whole word", "Palavra inteira"},
    {"Word Wrap", "Quebra de linha"},
    {"Wrap Symbol", "Símbolo de quebra"},
    {"Wrap around", "Voltar ao início"},
    {"Zoom &In", "Ampliar"},
    {"Zoom &Out", "Reduzir"},
    {"length : %1    lines : %2", "comprimento: %1    linhas: %2"},
    {"lowercase", "minúsculas"},
    {" - stopped", " - interrompido"},
    {"%1 files searched...", "%1 arquivos pesquisados..."},
    {"%1 hits in %2 files of %3 searched.", "%1 ocorrências em %2 arquivos dos %3 pesquisados."},
    {"%1 plugin(s) checked, %2 update(s) available.", "%1 plugin(s) verificado(s), %2 atualização(ões) disponível(is)."},
    {"%1 plugins in the official list, %2 shown; %3 have an equivalent in Quill.", "%1 plugins na lista oficial, %2 mostrados; %3 têm equivalente no Quill."},
    {"%1 replacement(s)", "%1 substituição(ões)"},
    {"%1 was changed on disk and reloaded.", "%1 foi alterado no disco e recarregado."},
    {"%1\n\nThis file has been modified by another program, and it also has unsaved changes here. Reload it and lose the changes?", "%1\n\nEste arquivo foi modificado por outro programa e também tem alterações não salvas aqui. Recarregar e perder as alterações?"},
    {"Add Files", "Adicionar arquivos"},
    {"Add Files from Directory", "Adicionar arquivos de uma pasta"},
    {"Add Files from Directory...", "Adicionar arquivos de uma pasta..."},
    {"Add Files...", "Adicionar arquivos..."},
    {"Add Folder", "Adicionar pasta"},
    {"Add \"Edit with Quill\" to the File Manager Menu", "Adicionar \"Editar com o Quill\" ao menu do gerenciador de arquivos"},
    {"Allow folding of comments", "Permitir dobrar comentários"},
    {"Always", "Sempre"},
    {"Apply Colour to Tab", "Aplicar cor à aba"},
    {"Automatic (system language)", "Automático (idioma do sistema)"},
    {"Background", "Fundo"},
    {"Backward direction", "Para trás"},
    {"Black", "Preto"},
    {"Block comment close:", "Fim do comentário de bloco:"},
    {"Block comment open:", "Início do comentário de bloco:"},
    {"Blue", "Azul"},
    {"Bold", "Negrito"},
    {"Bold / Italic / Underline", "Negrito / Itálico / Sublinhado"},
    {"Bookmark", "Favorito"},
    {"Bookmark line", "Marcar a linha com favorito"},
    {"Cancel", "Cancelar"},
    {"Character", "Caractere"},
    {"Characters: %1\nWords: %2\nLines: %3\nBytes (UTF-8): %4", "Caracteres: %1\nPalavras: %2\nLinhas: %3\nBytes (UTF-8): %4"},
    {"Check for updates", "Verificar atualizações"},
    {"Choose a project panel with a folder.", "Escolha um painel de projeto que tenha uma pasta."},
    {"Clear all marks", "Limpar todas as marcas"},
    {"Click to open", "Clique para abrir"},
    {"Close ((EOL)) = end of line", "Fechar ((EOL)) = fim de linha"},
    {"Colour", "Cor"},
    {"Colour 1 (Yellow)", "Cor 1 (amarelo)"},
    {"Colour 2 (Green)", "Cor 2 (verde)"},
    {"Colour 3 (Blue)", "Cor 3 (azul)"},
    {"Colour 4 (Orange)", "Cor 4 (laranja)"},
    {"Colour 5 (Pink)", "Cor 5 (rosa)"},
    {"Column Mode Tip", "Dica do modo coluna"},
    {"Column Mode Tip...", "Dica do modo coluna..."},
    {"Comment && Operators", "Comentário && operadores"},
    {"Community Forum", "Fórum da comunidade"},
    {"Copy Marked Text", "Copiar o texto marcado"},
    {"Could not check for updates.", "Não foi possível verificar atualizações."},
    {"Could not copy the plugin to %1.", "Não foi possível copiar o plugin para %1."},
    {"Could not download the list.", "Não foi possível baixar a lista."},
    {"Could not download the update.", "Não foi possível baixar a atualização."},
    {"Could not keep the old plugin.", "Não foi possível guardar o plugin antigo."},
    {"Could not write the new plugin.", "Não foi possível gravar o novo plugin."},
    {"Count: %1 match(es)", "Contagem: %1 ocorrência(s)"},
    {"Create New...", "Criar novo..."},
    {"Create new language", "Criar nova linguagem"},
    {"Current recorded macro", "Macro gravada atual"},
    {"Custom", "Personalizado"},
    {"Custom address ($(CURRENT_SELECTION) is the selected text):", "Endereço personalizado ($(CURRENT_SELECTION) é o texto selecionado):"},
    {"Customized", "Personalizado"},
    {"Cyan", "Ciano"},
    {"Darker text", "Texto mais escuro"},
    {"Define your language...", "Definir sua linguagem..."},
    {"Delimiter %1", "Delimitador %1"},
    {"Delimiters", "Delimitadores"},
    {"Description", "Descrição"},
    {"Dim Inactive Tabs", "Escurecer abas inativas"},
    {"Directory :", "Pasta :"},
    {"Disabled", "Desativado"},
    {"Disabled edge", "Borda desativada"},
    {"Disabled text", "Texto desativado"},
    {"Document tabs", "Abas de documentos"},
    {"Downloading the list...", "Baixando a lista..."},
    {"Enabled", "Ativado"},
    {"Encoding of new documents:", "Codificação dos novos documentos:"},
    {"Error background", "Fundo de erro"},
    {"Escape", "Escape"},
    {"Export Settings as XML", "Exportar configurações como XML"},
    {"Export Settings as XML...", "Exportar configurações como XML..."},
    {"Export Shortcuts", "Exportar atalhos"},
    {"Export User Defined Language", "Exportar linguagem definida pelo usuário"},
    {"Export...", "Exportar..."},
    {"Ext.:", "Ext.:"},
    {"Extended (\\n, \\r, \\t, \\0, \\x...)", "Estendido (\\n, \\r, \\t, \\0, \\x...)"},
    {"File Association", "Associação de arquivos"},
    {"File manager integration installed: %1 file(s).", "Integração com o gerenciador de arquivos instalada: %1 arquivo(s)."},
    {"File not found: locate it", "Arquivo não encontrado: localize-o"},
    {"File updated", "Arquivo atualizado"},
    {"Filters :", "Filtros :"},
    {"Find", "Localizar"},
    {"Find characters in range", "Localizar caracteres em intervalo"},
    {"Non-ASCII Characters (128-255)", "Caracteres não ASCII (128-255)"},
    {"ASCII Characters (0-127)", "Caracteres ASCII (0-127)"},
    {"My range:", "Meu intervalo:"},
    {"Down", "Para baixo"},
    {"Up", "Para cima"},
    {"Find: Can't find the text", "Localizar: não foi possível encontrar o texto"},
    {"Find All in All Opened Documents", "Localizar tudo em todos os documentos abertos"},
    {"Find All in Current Document", "Localizar tudo no documento atual"},
    {"Find All: %1 match(es) in the current document", "Localizar tudo: %1 ocorrência(s) no documento atual"},
    {"Find All: search finished in %1 opened documents", "Localizar tudo: busca concluída em %1 documentos abertos"},
    {"Find in Projects", "Localizar nos projetos"},
    {"Find in Projects...", "Localizar nos projetos..."},
    {"Find what :", "Localizar :"},
    {"Find: Can't find the text \"%1\"", "Localizar: não foi possível encontrar o texto \"%1\""},
    {"Fold: click to collapse or expand", "Dobra: clique para recolher ou expandir"},
    {"Folder && Default", "Pasta && padrão"},
    {"Folding in code 1", "Dobra no código 1"},
    {"Folding in code 2", "Dobra no código 2"},
    {"Folding in comment", "Dobra em comentário"},
    {"Follow current doc.", "Seguir o doc. atual"},
    {"Foreground", "Primeiro plano"},
    {"Function Parameters Hint", "Dica dos parâmetros da função"},
    {"Function Parameters Next Hint", "Próxima dica dos parâmetros da função"},
    {"Function Parameters Previous Hint", "Dica anterior dos parâmetros da função"},
    {"Green", "Verde"},
    {"Hold Alt and drag with the mouse to select a block, or use Begin/End Select in Column Mode.", "Segure Alt e arraste com o mouse para selecionar um bloco, ou use Iniciar/Terminar seleção no modo coluna."},
    {"Hot background", "Fundo em destaque"},
    {"Hot edge", "Borda em destaque"},
    {"Ignore case", "Ignorar maiúsculas e minúsculas"},
    {"Import", "Importar"},
    {"Import Notepad++ Settings", "Importar configurações do Notepad++"},
    {"Import Notepad++ Settings...", "Importar configurações do Notepad++..."},
    {"Import Shortcuts", "Importar atalhos"},
    {"Import User Defined Language", "Importar linguagem definida pelo usuário"},
    {"Import...", "Importar..."},
    {"In selection", "Na seleção"},
    {"Included in Quill (%1)", "Incluído no Quill (%1)"},
    {"Increase by:", "Aumentar de:"},
    {"Initial number:", "Número inicial:"},
    {"Install plugin", "Instalar plugin"},
    {"Interface language (applies on restart):", "Idioma da interface (vale ao reiniciar):"},
    {"Italic", "Itálico"},
    {"Keyword Lists", "Listas de palavras-chave"},
    {"Keywords %1", "Palavras-chave %1"},
    {"Language Tab Size", "Tamanho da tabulação por linguagem"},
    {"Language saved: %1", "Linguagem salva: %1"},
    {"Language:", "Linguagem:"},
    {"Languages imported: %1", "Linguagens importadas: %1"},
    {"Leading:", "Do começo:"},
    {"Line %1", "Linha %1"},
    {"Line %1: %2", "Linha %1: %2"},
    {"Line %1: a Shortcut needs a numeric id.", "Linha %1: um atalho precisa de um id numérico."},
    {"Line %1: the Key must be a number (virtual key code).", "Linha %1: a tecla deve ser um número (código de tecla virtual)."},
    {"Line %1: the root element must be NotepadPlus.", "Linha %1: o elemento raiz deve ser NotepadPlus."},
    {"Line changed and not saved", "Linha alterada e não salva"},
    {"Line changed and saved", "Linha alterada e salva"},
    {"Line comment close (empty: end of line):", "Fim do comentário de linha (vazio: fim da linha):"},
    {"Line comment open:", "Início do comentário de linha:"},
    {"Link text", "Texto do link"},
    {"Macro:", "Macro:"},
    {"Macros", "Macros"},
    {"Main menu", "Menu principal"},
    {"Mark: %1 match(es)", "Marcar: %1 ocorrência(s)"},
    {"Marked text copied to the clipboard.", "Texto marcado copiado para a área de transferência."},
    {"Match whole word only", "Somente palavra inteira"},
    {"Middle", "Meio"},
    {"Modify Shortcut/Delete Command", "Modificar atalho/excluir comando"},
    {"Modify Shortcut/Delete Command...", "Modificar atalho/excluir comando..."},
    {"Modify Shortcut/Delete Macro", "Modificar atalho/excluir macro"},
    {"Modify shortcut...", "Modificar atalho..."},
    {"More", "Mais"},
    {"More options", "Mais opções"},
    {"Move Down", "Mover para baixo"},
    {"Move Tab to End", "Mover aba para o fim"},
    {"Move Up", "Mover para cima"},
    {"Move/Clone to Other View", "Mover/clonar para a outra vista"},
    {"Multi-line Tab Bar", "Barra de abas em várias linhas"},
    {"Name", "Nome"},
    {"Name:", "Nome:"},
    {"New Workspace", "Novo espaço de trabalho"},
    {"No Colour", "Sem cor"},
    {"Notepad++ settings (config.xml)", "Configurações do Notepad++ (config.xml)"},
    {"Number to Insert", "Número a inserir"},
    {"Olive", "Oliva"},
    {"On losing focus", "Ao perder o foco"},
    {"Open Workspace", "Abrir espaço de trabalho"},
    {"Open Workspace...", "Abrir espaço de trabalho..."},
    {"Open user defined languages folder", "Abrir a pasta das linguagens definidas pelo usuário"},
    {"Operators 1 (separated by spaces):", "Operadores 1 (separados por espaços):"},
    {"Operators 2 (separated by spaces):", "Operadores 2 (separados por espaços):"},
    {"Orange", "Laranja"},
    {"Paste HTML Content", "Colar conteúdo HTML"},
    {"Paste RTF Content", "Colar conteúdo RTF"},
    {"Path", "Caminho"},
    {"Path Completion", "Completar caminho"},
    {"Pink", "Rosa"},
    {"Plugin", "Plugin"},
    {"Plugin commands", "Comandos de plugins"},
    {"Plugin lists", "Listas de plugins"},
    {"Plugin updates", "Atualizações de plugins"},
    {"Plugins that come with Quill cannot be removed; disable them instead.", "Os plugins que vêm com o Quill não podem ser removidos; desative-os."},
    {"Prefix mode", "Modo prefixo"},
    {"Print", "Imprimir"},
    {"Print Now", "Imprimir agora"},
    {"Print line numbers", "Imprimir números de linha"},
    {"Project tree", "Árvore do projeto"},
    {"Proxy (http://host:port, empty for none):", "Proxy (http://host:porta, vazio para nenhum):"},
    {"Pure background", "Fundo puro"},
    {"Purge for each search", "Limpar a cada busca"},
    {"Purple", "Roxo"},
    {"Quill %1 is available (you have %2). Open the download page?", "O Quill %1 está disponível (você tem o %2). Abrir a página de download?"},
    {"Quill %1\nPlugin API %2\nQt %3\nOS: %4\nCPU: %5 (%6 cores)\nLocale: %7\nSettings: %8\nPlugins loaded: %9\n%10", "Quill %1\nAPI de plugins %2\nQt %3\nSO: %4\nCPU: %5 (%6 núcleos)\nIdioma: %7\nConfigurações: %8\nPlugins carregados: %9\n%10"},
    {"Quill is now the default editor for text files.", "O Quill agora é o editor padrão dos arquivos de texto."},
    {"Recent files imported: %1", "Arquivos recentes importados: %1"},
    {"Record a macro first.", "Grave uma macro primeiro."},
    {"Recording macro...", "Gravando macro..."},
    {"Red", "Vermelho"},
    {"Redact Selection", "Tarjar a seleção"},
    {"Registered extensions (open with Quill):", "Extensões registradas (abrir com o Quill):"},
    {"Reload Workspace", "Recarregar espaço de trabalho"},
    {"Remove %1?", "Remover %1?"},
    {"Remove Colour", "Remover cor"},
    {"Remove the language %1?", "Remover a linguagem %1?"},
    {"Repeat:", "Repetir:"},
    {"Replace All in All Opened Documents", "Substituir tudo em todos os documentos abertos"},
    {"Are you sure?", "Tem certeza?"},
    {"Are you sure you want to replace all occurrences in all open documents?", "Tem certeza de que quer substituir todas as ocorrências em todos os documentos abertos?"},
    {"Replace: 1 occurrence was replaced.", "Substituir: 1 ocorrência foi substituída."},
    {"Replace All in All Opened Documents: %1 occurrences were replaced", "Substituir tudo em todos os documentos abertos: %1 ocorrências substituídas"},
    {"Replace All: %1 occurrences were replaced", "Substituir tudo: %1 ocorrências substituídas"},
    {"Replace \"%1\" with \"%2\" in the files of %3? This cannot be undone.", "Substituir \"%1\" por \"%2\" nos arquivos de %3? Isto não pode ser desfeito."},
    {"Replace \"%1\" with \"%2\" in the selected projects? This cannot be undone.", "Substituir \"%1\" por \"%2\" nos projetos selecionados? Isto não pode ser desfeito."},
    {"Replace by space", "Substituir por espaço"},
    {"Replace in Projects", "Substituir nos projetos"},
    {"Replace with :", "Substituir por :"},
    {"Run a Macro Multiple Times", "Executar uma macro várias vezes"},
    {"Run commands", "Comandos de execução"},
    {"Run until the end of file", "Executar até o fim do arquivo"},
    {"Save", "Salvar"},
    {"Save As...", "Salvar como..."},
    {"Save Currently Recorded Macro", "Salvar a macro gravada atual"},
    {"Save Workspace", "Salvar espaço de trabalho"},
    {"Save Workspace As", "Salvar espaço de trabalho como"},
    {"Save all modified documents?", "Salvar todos os documentos modificados?"},
    {"Save the command...", "Salvar o comando..."},
    {"Save...", "Salvar..."},
    {"Scintilla commands", "Comandos do Scintilla"},
    {"Search", "Pesquisar"},
    {"Search Mode", "Modo de busca"},
    {"Search \"%1\" (%2 hits in %3 files of %4 searched)%5", "Busca \"%1\" (%2 ocorrências em %3 arquivos dos %4 pesquisados)%5"},
    {"Search \"%1\" (searching...)\n", "Busca \"%1\" (pesquisando...)\n"},
    {"Searching...", "Pesquisando..."},
    {"Session (*.%1)", "Sessão (*.%1)"},
    {"Set Updater Proxy", "Definir o proxy do atualizador"},
    {"Shortcut Mapper (Macros)...", "Mapeador de atalhos (macros)..."},
    {"Shortcut Mapper (Run Commands)...", "Mapeador de atalhos (comandos de execução)..."},
    {"Shortcut categories", "Categorias de atalhos"},
    {"Shortcut:", "Atalho:"},
    {"Shortcuts imported: %1", "Atalhos importados: %1"},
    {"Size", "Tamanho"},
    {"Softer background", "Fundo mais suave"},
    {"Spaces", "Espaços"},
    {"State", "Estado"},
    {"Status", "Situação"},
    {"Styler", "Estilo"},
    {"Supported extensions:", "Extensões suportadas:"},
    {"Tab size:", "Tamanho da tabulação:"},
    {"Text", "Texto"},
    {"Text to Insert", "Texto a inserir"},
    {"The 'curl' program is needed to check for updates.", "O programa 'curl' é necessário para verificar atualizações."},
    {"The 'curl' program is needed to download the list.", "O programa 'curl' é necessário para baixar a lista."},
    {"The Program to Run:", "O programa a executar:"},
    {"The file could not be opened.", "Não foi possível abrir o arquivo."},
    {"The file has no user defined language.", "O arquivo não tem linguagem definida pelo usuário."},
    {"The file is empty.", "O arquivo está vazio."},
    {"The language could not be saved.", "Não foi possível salvar a linguagem."},
    {"The regular expression is not valid.", "A expressão regular não é válida."},
    {"The settings file could not be read.", "Não foi possível ler o arquivo de configurações."},
    {"The shortcuts file could not be read.", "Não foi possível ler o arquivo de atalhos."},
    {"The workspace file could not be read.", "Não foi possível ler o arquivo do espaço de trabalho."},
    {"This file is on a network path: opening and saving may be slow.", "Este arquivo está num caminho de rede: abrir e salvar pode ser lento."},
    {"Tone:", "Tom:"},
    {"Transparency", "Transparência"},
    {"Type", "Tipo"},
    {"Type a text and choose an existing folder.", "Digite um texto e escolha uma pasta existente."},
    {"Underline", "Sublinhado"},
    {"Update the selected plugin", "Atualizar o plugin selecionado"},
    {"Updated. Restart Quill to use the new version.", "Atualizado. Reinicie o Quill para usar a nova versão."},
    {"Updates", "Atualizações"},
    {"Use the default (Editing page)", "Usar o padrão (página Edição)"},
    {"User Defined Language", "Linguagem definida pelo usuário"},
    {"User Defined Language Collection Site", "Site de coleção de linguagens definidas pelo usuário"},
    {"User language sections", "Seções da linguagem do usuário"},
    {"User language:", "Linguagem do usuário:"},
    {"Value", "Valor"},
    {"Variables: $(FULL_CURRENT_PATH) $(CURRENT_DIRECTORY) $(FILE_NAME) $(NAME_PART) $(EXT_PART) $(CURRENT_WORD) $(CURRENT_LINE) $(CURRENT_COLUMN) $(NPP_DIRECTORY)", "Variáveis: $(FULL_CURRENT_PATH) $(CURRENT_DIRECTORY) $(FILE_NAME) $(NAME_PART) $(EXT_PART) $(CURRENT_WORD) $(CURRENT_LINE) $(CURRENT_COLUMN) $(NPP_DIRECTORY)"},
    {"Version", "Versão"},
    {"Warn when a file is on a network path", "Avisar quando o arquivo estiver num caminho de rede"},
    {"Wiki / FAQ", "Wiki / Perguntas frequentes"},
    {"Workspace", "Espaço de trabalho"},
    {"Workspace (*.%1)", "Espaço de trabalho (*.%1)"},
    {"Workspace menu", "Menu do espaço de trabalho"},
    {"Yellow", "Amarelo"},
    {"You have the latest version (%1).", "Você tem a versão mais recente (%1)."},
    {"Zeros", "Zeros"},
    {"new %1", "novo %1"},
    {"Recent Window", "Janela recente"},
    {"up to date", "atualizado"},
};

// Busca no dicionário; sem tradução devolve nulo, e o Qt usa o texto em inglês.
class PortugueseTranslator : public QTranslator {
public:
    QString translate(const char* context, const char* sourceText, const char* disambiguation, int n) const override {
        Q_UNUSED(context);
        Q_UNUSED(disambiguation);
        Q_UNUSED(n);
        if (!sourceText) return QString();
        static const QHash<QByteArray, QString> table = [] {
            QHash<QByteArray, QString> t;
            for (const Pair& p : kPortuguese) t.insert(QByteArray(p.en), QString::fromUtf8(p.pt));
            return t;
        }();
        const QString out = table.value(QByteArray(sourceText));
        if (!out.isNull()) recordReverse(out, QString::fromUtf8(sourceText));
        return out;
    }
};

}  // namespace

// ---------------------------------------------------------------- idiomas do Notepad++ (nativeLang/*.xml)

namespace {

// Atributos que identificam o elemento (não são texto a traduzir).
bool isIdentity(const QString& name) {
    static const QSet<QString> ids = {"id", "menuId", "subMenuId", "CMDID", "folderName", "index", "idName", "subId"};
    return ids.contains(name);
}

// Lê o arquivo e devolve chave (caminho + identidade + atributo) -> texto.
QHash<QString, QString> readNativeLang(const QString& file, QString* displayName = nullptr) {
    QHash<QString, QString> out;
    QFile f(file);
    if (!f.open(QIODevice::ReadOnly)) return out;
    QXmlStreamReader xml(&f);
    QStringList path;
    while (!xml.atEnd()) {
        xml.readNext();
        if (xml.isStartElement()) {
            const QXmlStreamAttributes attrs = xml.attributes();
            if (xml.name() == QLatin1String("Native-Langue") && displayName) *displayName = attrs.value("name").toString();
            QString identity;
            for (const auto& a : attrs) if (isIdentity(a.name().toString())) identity += a.name().toString() + '=' + a.value().toString() + ';';
            QString element = xml.name().toString();
            path << element + '[' + identity + ']';
            const QString base = path.join('/');
            for (const auto& a : attrs) {
                if (isIdentity(a.name().toString())) continue;
                const QString key = a.name().toString();
                if (key == QLatin1String("filename") || key == QLatin1String("version")) continue;
                out.insert(base + '@' + key, a.value().toString());
            }
        } else if (xml.isEndElement() && !path.isEmpty()) {
            path.removeLast();
        }
    }
    return out;
}

QString normalizeSource(QString s) {
    s.remove('&');
    if (s.endsWith(QStringLiteral("..."))) s.chop(3);
    else if (s.endsWith(QChar(0x2026))) s.chop(1);
    return s.trimmed();
}

class NativeLangTranslator : public QTranslator {
public:
    QString translate(const char*, const char* sourceText, const char*, int) const override {
        if (!sourceText) return QString();
        const QString source = QString::fromUtf8(sourceText);
        const QString key = normalizeSource(source);
        if (key.isEmpty()) return QString();
        {   // texto exato (com as reticências): "Run..." e "Run" são itens diferentes no Notepad++
            QString exact = source;
            exact.remove('&');
            const auto hit = exact_.constFind(exact.trimmed());
            if (hit != exact_.constEnd()) { recordReverse(hit.value(), source); return hit.value(); }
        }
        auto it = table_.constFind(key);
        if (it == table_.constEnd()) return QString();
        QString text = it.value();
        const bool dots = source.endsWith(QStringLiteral("..."));
        if (dots && !text.endsWith(QStringLiteral("...")) && !text.endsWith(QChar(0x2026))) text += QStringLiteral("...");
        if (!source.contains('&')) text.remove('&');  // o texto sem atalho no código continua sem atalho (o código compara títulos)
        recordReverse(text, source);
        return text;
    }
    QHash<QString, QString> table_;
    QHash<QString, QString> exact_;
};

}  // namespace

QString nativeLangDirectory() {
    const QString installed = QCoreApplication::applicationDirPath() + QStringLiteral("/../share/quill/nativeLang");
    if (QFileInfo(installed).isDir()) return QFileInfo(installed).absoluteFilePath();
    return QStringLiteral(QUILL_NATIVELANG_DIR);
}

QList<QPair<QString, QString>> nativeLanguages() {
    QList<QPair<QString, QString>> list;
    const QDir dir(nativeLangDirectory());
    for (const QString& file : dir.entryList({QStringLiteral("*.xml")}, QDir::Files, QDir::Name)) {
        const QString stem = QFileInfo(file).completeBaseName();
        if (stem == QLatin1String("english") || stem == QLatin1String("english_customizable")) continue;
        QString display;
        QFile f(dir.filePath(file));
        if (f.open(QIODevice::ReadOnly)) {
            QXmlStreamReader xml(&f);
            while (!xml.atEnd()) {
                xml.readNext();
                if (xml.isStartElement() && xml.name() == QLatin1String("Native-Langue")) {
                    display = xml.attributes().value("name").toString();
                    break;
                }
            }
        }
        list.append({stem, display.isEmpty() ? stem : display});
    }
    return list;
}

QTranslator* createNativeLangTranslator(const QString& stem) {
    const QString dir = nativeLangDirectory();
    const QHash<QString, QString> english = readNativeLang(dir + "/english.xml");
    const QHash<QString, QString> target = readNativeLang(dir + "/" + stem + ".xml");
    if (english.isEmpty() || target.isEmpty()) return nullptr;
    auto* tr = new NativeLangTranslator;
    // Textos iguais em lugares diferentes (a janela "Edit" e o menu "Edit"): quem vem por último vence; o menu vem depois das janelas,
    // e os nomes dos menus principais (Entries) por último de todos.
    QList<QString> keys = english.keys();
    auto rank = [](const QString& k) {
        if (k.contains(QStringLiteral("/Menu[")) && k.contains(QStringLiteral("/Main[")) && k.contains(QStringLiteral("/Entries["))) return 3;  // os menus principais
        return k.contains(QStringLiteral("/Menu[")) ? 2 : (k.contains(QStringLiteral("/Entries[")) ? 1 : 0);
    };
    std::stable_sort(keys.begin(), keys.end(), [&](const QString& x, const QString& y) { return rank(x) < rank(y); });
    for (const QString& key : keys) {
        auto t = target.constFind(key);
        if (t == target.constEnd() || t.value().isEmpty()) continue;
        QString exactSource = english.value(key);
        exactSource.remove('&');
        exactSource = exactSource.trimmed();
        const QString src = normalizeSource(english.value(key));
        if (src.isEmpty() || src.contains('\n')) continue;
        QString exactText = t.value();
        exactText.remove('&');
        if (exactSource.endsWith(QStringLiteral("..."))) tr->exact_.insert(exactSource, exactText);
        QString translated = t.value();
        if (translated.endsWith(QStringLiteral("..."))) translated.chop(3);
        else if (translated.endsWith(QChar(0x2026))) translated.chop(1);
        tr->table_.insert(src, translated);
    }
    return tr;
}

QTranslator* createPortugueseTranslator() {
    return new PortugueseTranslator;
}

void installInterfaceLanguage(QCoreApplication* app) {
    const QString chosen = QSettings(QStringLiteral("Quill"), QStringLiteral("Quill")).value(QStringLiteral("uiLanguage")).toString();
    const bool portuguese = chosen == QLatin1String("pt_BR") || (chosen.isEmpty() && QLocale().name().startsWith(QLatin1String("pt")));
    if (chosen.startsWith(QLatin1String("npp:"))) {  // idioma do Notepad++
        if (QTranslator* t = createNativeLangTranslator(chosen.mid(4))) app->installTranslator(t);
        return;
    }
    if (chosen.isEmpty() && QLocale().name() == QLatin1String("pt_PT")) {  // português de Portugal: o idioma "portuguese" do Notepad++
        if (QTranslator* t = createNativeLangTranslator(QStringLiteral("portuguese"))) { app->installTranslator(t); return; }
    }
    if (portuguese) {
        if (QTranslator* t = createNativeLangTranslator(QStringLiteral("brazilian_portuguese"))) app->installTranslator(t);  // base
        app->installTranslator(createPortugueseTranslator());  // o dicionário próprio tem prioridade
    }
}

#include <QMenu>
#include <QMenuBar>

QMenu* addTopMenu(QMenuBar* bar, const char* english) {
    QMenu* menu = bar->addMenu(QCoreApplication::translate("MainWindow", english));
    menu->menuAction()->setProperty("quillText", QString::fromUtf8(english));
    return menu;
}
