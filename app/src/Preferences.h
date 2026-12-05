// Opções das Preferências guiadas por tabela: cada opção tem página, chave nas configurações, texto (o do Notepad++),
// tipo e valor padrão. O diálogo monta os controles pela tabela e grava ao confirmar; o resto do programa lê as chaves.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <QFont>
#include <QListWidget>
#include <QStackedWidget>
#include <QString>
#include <QStringList>
#include <QVariant>

#include <functional>
#include <vector>

namespace Prefs {

struct Opt {
    const char* page;      // título da página (o mesmo de addPage no diálogo)
    const char* key;       // chave em QSettings
    const char* label;     // texto em inglês (o do Notepad++)
    char type;             // 'b' marcar, 'i' número, 's' texto, 'c' escolha
    QVariant def;
    int min = 0;
    int max = 0;
    QStringList choices;   // tipo 'c': o valor guardado é o índice
};

const std::vector<Opt>& options();

// Acrescenta as opções da tabela às páginas do diálogo. Devolve a função que grava os valores.
std::function<void()> buildInto(QListWidget* pages, QStackedWidget* stack);

// Valor atual de uma opção (com o padrão da tabela).
QVariant value(const char* key);
bool flag(const char* key);
int number(const char* key);

}  // namespace Prefs

// Fonte do cabeçalho e do rodapé da impressão (Printer.cpp): Arial 9 quando o nome está vazio ou o tamanho é zero.
QFont printBandFont(const QString& name, int size, bool bold, bool italic);
