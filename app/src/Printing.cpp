// Impressão: realce de sintaxe, cores, margens, cabeçalho e rodapé com variáveis (Preferências > Impressão).
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "MainWindow.h"
#include "Preferences.h"
#include "ScintillaEditBase.h"

#include <QAbstractTextDocumentLayout>
#include <QDateTime>
#include <QFileInfo>
#include <QFont>
#include <QPageLayout>
#include <QPainter>
#include <QPrinter>
#include <QSettings>
#include <QTextDocument>

#include <map>

#include "Scintilla.h"

namespace {

QString escape(const QString& s) {
    QString out;
    for (const QChar c : s) {
        if (c == '<') out += "&lt;";
        else if (c == '>') out += "&gt;";
        else if (c == '&') out += "&amp;";
        else if (c == ' ') out += "&nbsp;";
        else if (c == '\t') out += "&nbsp;&nbsp;&nbsp;&nbsp;";
        else out += c;
    }
    return out;
}

QColor fromBgr(intptr_t bgr) { return QColor(bgr & 0xFF, (bgr >> 8) & 0xFF, (bgr >> 16) & 0xFF); }

}  // namespace

// Variáveis do Notepad++ no cabeçalho e no rodapé.
QString MainWindow::expandPrintVariables(QString text, ScintillaEditBase* e, int page) const {
    const Document* d = documentFor(e);
    const QString path = d ? QString::fromStdString(d->path) : QString();
    const QFileInfo info(path);
    text.replace("$(FULL_CURRENT_PATH)", path.isEmpty() ? (d ? tr("Untitled %1").arg(d->untitled) : QString()) : path);
    text.replace("$(FILE_NAME)", path.isEmpty() ? (d ? tr("Untitled %1").arg(d->untitled) : QString()) : info.fileName());
    text.replace("$(FILE_DIR)", info.absolutePath());
    text.replace("$(CURRENT_PRINTING_PAGE)", QString::number(page));
    text.replace("$(SHORT_DATE)", QLocale().toString(QDate::currentDate(), QLocale::ShortFormat));
    text.replace("$(LONG_DATE)", QLocale().toString(QDate::currentDate(), QLocale::LongFormat));
    text.replace("$(TIME)", QLocale().toString(QTime::currentTime(), QLocale::ShortFormat));
    return text;
}

// HTML do documento com as cores do editor, segundo o modo de cor escolhido.
QString MainWindow::printHtml(ScintillaEditBase* e) const {
    const int colorMode = Prefs::number("printOption");  // 0 WYSIWYG, 1 inverter, 2 preto no branco, 3 sem fundo
    const bool numbers = QSettings("Quill", "Quill").value("printLineNumbers", false).toBool();
    const intptr_t length = e->send(SCI_GETLENGTH, 0, 0);
    QByteArray bytes(static_cast<int>(length) + 1, '\0');
    e->send(SCI_GETTEXT, static_cast<uintptr_t>(length + 1), reinterpret_cast<intptr_t>(bytes.data()));
    bytes.resize(static_cast<int>(length));
    struct Look { QColor fore, back; bool bold, italic, underline; };
    std::map<int, Look> looks;
    auto lookOf = [&](int style) -> const Look& {
        auto it = looks.find(style);
        if (it != looks.end()) return it->second;
        Look l{fromBgr(e->send(SCI_STYLEGETFORE, static_cast<uintptr_t>(style), 0)), fromBgr(e->send(SCI_STYLEGETBACK, static_cast<uintptr_t>(style), 0)),
               e->send(SCI_STYLEGETBOLD, static_cast<uintptr_t>(style), 0) != 0, e->send(SCI_STYLEGETITALIC, static_cast<uintptr_t>(style), 0) != 0,
               e->send(SCI_STYLEGETUNDERLINE, static_cast<uintptr_t>(style), 0) != 0};
        if (colorMode == 1) { l.fore = QColor(255 - l.fore.red(), 255 - l.fore.green(), 255 - l.fore.blue()); l.back = QColor(255 - l.back.red(), 255 - l.back.green(), 255 - l.back.blue()); }
        else if (colorMode == 2) { l.fore = Qt::black; l.back = Qt::white; }
        else if (colorMode == 3) { l.back = Qt::white; }
        return looks.emplace(style, l).first->second;
    };
    QString html = "<html><body style=\"font-family:monospace;\"><pre style=\"margin:0\">";
    const int lines = static_cast<int>(e->send(SCI_GETLINECOUNT, 0, 0));
    const int width = QString::number(lines).size();
    for (int line = 0; line < lines; ++line) {
        const intptr_t start = e->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0);
        const intptr_t end = e->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0);
        if (numbers) html += QString("<span style=\"color:#808080\">%1  </span>").arg(line + 1, width).replace(" ", "&nbsp;");
        intptr_t p = start;
        while (p < end) {
            const int style = static_cast<int>(e->send(SCI_GETSTYLEAT, static_cast<uintptr_t>(p), 0));
            intptr_t q = p + 1;
            while (q < end && e->send(SCI_GETSTYLEAT, static_cast<uintptr_t>(q), 0) == style) ++q;
            const Look& l = lookOf(style);
            html += QString("<span style=\"color:%1;%2%3%4%5\">%6</span>")
                        .arg(l.fore.name(), colorMode == 3 || colorMode == 2 ? QString() : QString("background-color:%1;").arg(l.back.name()),
                             l.bold ? "font-weight:bold;" : "", l.italic ? "font-style:italic;" : "", l.underline ? "text-decoration:underline;" : "",
                             escape(QString::fromUtf8(bytes.constData() + p, static_cast<int>(q - p))));
            p = q;
        }
        html += "\n";
    }
    html += "</pre></body></html>";
    return html;
}

// Printer.cpp: cabeçalho e rodapé usam a fonte de headerFontName/headerFontSize (e do rodapé), Arial 9 quando vazios ou zero;
// headerFontStyle liga negrito (1) e itálico (2).
QFont printBandFont(const QString& name, int size, bool bold, bool italic) {
    QFont f(name.isEmpty() ? QStringLiteral("Arial") : name);
    f.setPointSize(size > 0 ? size : 9);
    f.setBold(bold);
    f.setItalic(italic);
    return f;
}

bool MainWindow::printEditor(QPrinter* printer, ScintillaEditBase* e) {
    if (!e) return false;
    QSettings s("Quill", "Quill");
    auto mm = [&](const char* key, double def) { return s.value(key, def).toDouble(); };
    printer->setPageMargins(QMarginsF(mm("margeLeft", 15), mm("margeTop", 15), mm("margeRight", 15), mm("margeBottom", 15)), QPageLayout::Millimeter);
    QTextDocument doc;
    doc.setHtml(printHtml(e));
    const QString header[3] = {s.value("printHeaderLeft").toString(), s.value("printHeaderMiddle").toString(), s.value("printHeaderRight").toString()};
    const QString footer[3] = {s.value("printFooterLeft").toString(), s.value("printFooterMiddle").toString(), s.value("printFooterRight").toString()};
    const bool hasHeader = !(header[0].isEmpty() && header[1].isEmpty() && header[2].isEmpty());
    const bool hasFooter = !(footer[0].isEmpty() && footer[1].isEmpty() && footer[2].isEmpty());
    QPainter painter(printer);
    const QRectF page = printer->pageRect(QPrinter::DevicePixel);
    const double dpmm = printer->resolution() / 25.4;
    const double bandH = 8 * dpmm;
    const double bodyH = page.height() - (hasHeader ? bandH : 0) - (hasFooter ? bandH : 0);
    doc.documentLayout()->setPaintDevice(printer);
    doc.setPageSize(QSizeF(page.width(), bodyH));
    const int pages = qMax(1, doc.pageCount());
    auto drawBand = [&](const QString (&parts)[3], double top, int number, const QFont& f) {
        painter.setFont(f);
        painter.setPen(Qt::black);
        const QRectF r(0, top, page.width(), bandH);
        painter.drawText(r, Qt::AlignLeft | Qt::AlignVCenter, expandPrintVariables(parts[0], e, number));
        painter.drawText(r, Qt::AlignHCenter | Qt::AlignVCenter, expandPrintVariables(parts[1], e, number));
        painter.drawText(r, Qt::AlignRight | Qt::AlignVCenter, expandPrintVariables(parts[2], e, number));
    };
    for (int p = 0; p < pages; ++p) {
        if (p > 0) printer->newPage();
        painter.save();
        painter.translate(0, hasHeader ? bandH : 0);
        painter.setClipRect(QRectF(0, 0, page.width(), bodyH));
        painter.translate(0, -p * bodyH);
        doc.drawContents(&painter, QRectF(0, p * bodyH, page.width(), bodyH));
        painter.restore();
        if (hasHeader) drawBand(header, 0, p + 1, printBandFont(s.value("headerFontName").toString(), s.value("headerFontSize", 0).toInt(),
                                                                s.value("printHeaderBold", false).toBool(), s.value("printHeaderItalic", false).toBool()));
        if (hasFooter) drawBand(footer, page.height() - bandH, p + 1, printBandFont(s.value("footerFontName").toString(), s.value("footerFontSize", 0).toInt(),
                                                                                  s.value("printFooterBold", false).toBool(), s.value("printFooterItalic", false).toBool()));
    }
    painter.end();
    return true;
}
