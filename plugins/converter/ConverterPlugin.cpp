// Converter para o Quill: ASCII <-> HEX e painel de conversão (ASCII, decimal, hexadecimal, octal e binário).
//
// Port do plugin Converter do Notepad++ (https://github.com/npp-plugins/converter), de Don HO, GPL-3.0-or-later.
// Mesmo comportamento e mesmo arquivo de configuração (converter.ini); o painel usa Qt.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include <QApplication>
#include <QClipboard>
#include <QDialog>
#include <QDir>
#include <QFileInfo>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPointer>
#include <QPushButton>
#include <QSettings>

#include <string>

#include "../common/PluginHelpers.h"

namespace {

NppData g_nppData;
constexpr int kCount = 7;
FuncItem g_funcs[kCount];

struct Params {
    bool insertSpace = false;
    bool uppercase = true;
    int charsPerLine = 16;
} g_params;

QString confPath() {
    wchar_t dir[4096] = {};
    SendMessage(g_nppData._nppHandle, NPPM_GETPLUGINSCONFIGDIR, 4096, reinterpret_cast<LPARAM>(dir));
    return QString::fromStdString(quill::wide_to_utf8(dir)) + "/converter.ini";
}

// Lê converter.ini; cria o arquivo com os valores padrão e as explicações se ele ainda não existe.
void loadConf() {
    const QString path = confPath();
    QDir().mkpath(QFileInfo(path).absolutePath());
    if (!QFileInfo::exists(path)) {
        QFile file(path);
        if (file.open(QIODevice::WriteOnly | QIODevice::Text)) {
            file.write(
                "; Parâmetros do comando ASCII -> Hex.\n"
                "; Se você editar este arquivo à mão, reinicie o Quill para valer.\n"
                "; * insertSpace: 1 põe um espaço entre os códigos hexadecimais; 0 não põe.\n"
                "; * uppercase: 1 escreve A-F em maiúsculas; 0 em minúsculas.\n"
                "; * nbCharPerLine: quebra a linha a cada tantos caracteres (0: sem quebra).\n"
                "[ascii2Hex]\n"
                "insertSpace=0\n"
                "uppercase=1\n"
                "nbCharPerLine=16\n");
        }
    }
    QSettings conf(path, QSettings::IniFormat);
    conf.beginGroup("ascii2Hex");
    g_params.insertSpace = conf.value("insertSpace", 0).toInt() != 0;
    g_params.uppercase = conf.value("uppercase", 1).toInt() != 0;
    g_params.charsPerLine = conf.value("nbCharPerLine", 16).toInt();
}

int hexValue(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

void ascii2Hex() {
    HWND view = qp::currentView(g_nppData);
    const std::string text = qp::selectedText(view);
    if (text.empty()) return;
    const int eolMode = static_cast<int>(qp::sci(view, SCI_GETEOLMODE));
    const char* eol = eolMode == SC_EOL_CRLF ? "\r\n" : eolMode == SC_EOL_CR ? "\r" : "\n";
    const char* digits = g_params.uppercase ? "0123456789ABCDEF" : "0123456789abcdef";
    std::string out;
    int inLine = 1;
    for (const char c : text) {
        bool breakLine = false;
        if (g_params.charsPerLine > 0) {
            if (inLine >= g_params.charsPerLine) {
                breakLine = true;
                inLine = 1;
            } else {
                ++inLine;
            }
        }
        const unsigned char u = static_cast<unsigned char>(c);
        out += digits[u >> 4];
        out += digits[u & 0xF];
        if (breakLine) out += eol;
        else if (g_params.insertSpace) out += ' ';
    }
    qp::replaceSelection(view, out);
}

// Converte o texto hexadecimal selecionado (pares de dígitos, com ou sem espaços) em bytes. Falso se não confere.
bool hexToBytes(const std::string& in, std::string& out) {
    enum { init, one, two } state = init;
    bool hasWhitespace = false;
    if (in.size() < 2) return false;
    if (in.size() >= 5) hasWhitespace = in[2] == ' ';
    for (size_t i = 0; i < in.size(); ++i) {
        const char c = in[i];
        if (c == ' ') {
            if (!hasWhitespace || state != two) return false;
            state = init;
        } else if (c == '\n' || c == '\r') {
            if (state != two && state != init) return false;
            state = init;
        } else if (hexValue(c) >= 0) {
            if (state == two) {
                if (hasWhitespace) return false;
                state = one;
            } else if (state == one) {
                out.push_back(static_cast<char>(hexValue(in[i - 1]) * 16 + hexValue(c)));
                state = two;
            } else {
                state = one;
            }
        } else {
            return false;
        }
    }
    return state != one;
}

void hex2Ascii() {
    HWND view = qp::currentView(g_nppData);
    const std::string text = qp::selectedText(view);
    if (text.empty()) return;
    std::string bytes;
    if (!hexToBytes(text, bytes)) {
        qp::message(g_nppData, "Hex format is not conformed", "Converter plugin");
        return;
    }
    qp::replaceSelection(view, bytes);
}

// Nome do caractere de controle (tabela ASCII).
QString asciiName(int v) {
    static const char* names[] = {"NUL", "SOH", "STX", "ETX", "EOT", "ENQ", "ACK", "BEL", "BS", "HT", "LF", "VT", "FF", "CR", "SO", "SI",
                                  "DLE", "DC1", "DC2", "DC3", "DC4", "NAK", "SYN", "ETB", "CAN", "EM", "SUB", "ESC", "FS", "GS", "RS", "US"};
    if (v < 32) return names[v];
    if (v == 32) return "SPACE";
    if (v == 127) return "DEL";
    return {};
}

class ConversionPanel : public QDialog {
public:
    ConversionPanel() : QDialog(nullptr) {
        setWindowTitle("Conversion Panel");
        QGridLayout* grid = new QGridLayout(this);
        struct Row { const char* label; QLineEdit** edit; };
        const Row rows[] = {{"ASCII", &ascii_}, {"Dec", &dec_}, {"Hex", &hex_}, {"Oct", &oct_}, {"Bin", &bin_}};
        int r = 0;
        for (const Row& row : rows) {
            *row.edit = new QLineEdit(this);
            QPushButton* copy = new QPushButton("Copy", this);
            QPushButton* insert = new QPushButton("Insert", this);
            grid->addWidget(new QLabel(row.label, this), r, 0);
            grid->addWidget(*row.edit, r, 1);
            grid->addWidget(copy, r, 2);
            grid->addWidget(insert, r, 3);
            QLineEdit* edit = *row.edit;
            connect(copy, &QPushButton::clicked, this, [edit]() { QApplication::clipboard()->setText(edit->text()); });
            connect(insert, &QPushButton::clicked, this, [this, edit]() { insertFrom(edit); });
            connect(edit, &QLineEdit::textEdited, this, [this, edit]() { changed(edit); });
            ++r;
        }
        ascii_->setMaxLength(1);
        info_ = new QLabel(this);
        grid->addWidget(info_, r, 0, 1, 4);
    }

private:
    // O valor (0..255) que o campo representa; -1 se vazio ou inválido.
    int valueOf(QLineEdit* edit) const {
        const QString t = edit->text();
        if (t.isEmpty()) return -1;
        bool ok = false;
        int v = -1;
        if (edit == ascii_) {
            const QByteArray latin = t.toLatin1();
            return latin.isEmpty() ? -1 : static_cast<unsigned char>(latin[0]);
        }
        if (edit == dec_) v = t.toInt(&ok, 10);
        else if (edit == hex_) v = t.toInt(&ok, 16);
        else if (edit == oct_) v = t.toInt(&ok, 8);
        else if (edit == bin_) v = t.toInt(&ok, 2);
        return ok && v >= 0 && v <= 255 ? v : -1;
    }

    void changed(QLineEdit* source) {
        const int v = valueOf(source);
        for (QLineEdit* e : {ascii_, dec_, hex_, oct_, bin_}) {
            if (e != source) e->clear();
        }
        info_->clear();
        if (v < 0) return;
        if (source != ascii_) ascii_->setText(v >= 32 && v < 127 ? QString(QChar(v)) : (v >= 160 ? QString(QChar(v)) : QString()));
        if (source != dec_) dec_->setText(QString::number(v));
        if (source != hex_) hex_->setText(QString::number(v, 16).toUpper());
        if (source != oct_) oct_->setText(QString::number(v, 8));
        if (source != bin_) bin_->setText(QString::number(v, 2));
        info_->setText(asciiName(v));
    }

    void insertFrom(QLineEdit* edit) {
        const std::string text = edit == ascii_ ? edit->text().toUtf8().toStdString() : edit->text().toStdString();
        if (text.empty()) return;
        HWND view = qp::currentView(g_nppData);
        qp::sci(view, SCI_REPLACESEL, 0, reinterpret_cast<LPARAM>(text.c_str()));
    }

    QLineEdit* ascii_ = nullptr;
    QLineEdit* dec_ = nullptr;
    QLineEdit* hex_ = nullptr;
    QLineEdit* oct_ = nullptr;
    QLineEdit* bin_ = nullptr;
    QLabel* info_ = nullptr;
};

QPointer<ConversionPanel> g_panel;

void conversionPanel() {
    if (!g_panel) g_panel = new ConversionPanel;
    g_panel->show();
    g_panel->raise();
    g_panel->activateWindow();
}

void editConf() {
    const std::wstring path = quill::utf8_to_wide(confPath().toStdString());
    SendMessage(g_nppData._nppHandle, NPPM_DOOPEN, 0, reinterpret_cast<LPARAM>(path.c_str()));
}

void about() {
    qp::message(g_nppData, "Converter\nASCII <-> HEX e painel de conversão.\n\nPort do plugin do Notepad++ (Don HO), GPL-3.0-or-later.",
                "Converter Plugin");
}

FuncItem* funcs() {
    static bool ready = false;
    if (!ready) {
        loadConf();
        const struct { const wchar_t* name; PFUNCPLUGINCMD func; } items[kCount] = {
            {L"ASCII -> HEX", ascii2Hex}, {L"HEX -> ASCII", hex2Ascii}, {L"-SEPARATOR-", nullptr}, {L"Conversion Panel", conversionPanel},
            {L"-SEPARATOR-", nullptr}, {L"Edit Configuration File", editConf}, {L"About", about}};
        for (int i = 0; i < kCount; ++i) qp::setItem(g_funcs[i], items[i].name, items[i].func);
        ready = true;
    }
    return g_funcs;
}

}  // namespace

QUILL_PLUGIN_BASE_EXPORTS(L"Converter", kCount, funcs)
