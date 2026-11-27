// Interface acessível do editor: texto, cursor, seleção e edição, em posições de caracteres (UTF-16) como o AT-SPI pede.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "Accessibility.h"

#include <QAccessible>
#include <QAccessibleWidget>
#include <QByteArray>
#include <QString>

#include "Scintilla.h"
#include "ScintillaEditBase.h"

namespace {

class EditorAccessible : public QAccessibleWidget, public QAccessibleTextInterface, public QAccessibleEditableTextInterface {
public:
    explicit EditorAccessible(ScintillaEditBase* editor) : QAccessibleWidget(editor, QAccessible::EditableText), editor_(editor) {}

    void* interface_cast(QAccessible::InterfaceType type) override {
        if (type == QAccessible::TextInterface) return static_cast<QAccessibleTextInterface*>(this);
        if (type == QAccessible::EditableTextInterface) return static_cast<QAccessibleEditableTextInterface*>(this);
        return QAccessibleWidget::interface_cast(type);
    }

    QString text(QAccessible::Text t) const override {
        if (t == QAccessible::Name) return widget()->accessibleName().isEmpty() ? QStringLiteral("Editor") : widget()->accessibleName();
        if (t == QAccessible::Value) return fullText();
        return QAccessibleWidget::text(t);
    }

    QAccessible::State state() const override {
        QAccessible::State s = QAccessibleWidget::state();
        s.editable = !editor_->send(SCI_GETREADONLY, 0, 0);
        s.multiLine = true;
        s.selectableText = true;
        return s;
    }

    QString attributes(int offset, int* startOffset, int* endOffset) const override {
        *startOffset = offset;
        *endOffset = qMin(characterCount(), offset + 1);
        return QString();
    }

    // ---- texto
    QString text(int start, int end) const override { return fullText().mid(start, end - start); }
    int characterCount() const override { return fullText().size(); }
    int cursorPosition() const override { return charOf(editor_->send(SCI_GETCURRENTPOS, 0, 0)); }
    void setCursorPosition(int position) override { editor_->send(SCI_GOTOPOS, byteOf(position), 0); }

    int selectionCount() const override { return editor_->send(SCI_GETSELECTIONEMPTY, 0, 0) ? 0 : 1; }
    void selection(int index, int* start, int* end) const override {
        if (index != 0 || selectionCount() == 0) {
            *start = *end = 0;
            return;
        }
        *start = charOf(editor_->send(SCI_GETSELECTIONSTART, 0, 0));
        *end = charOf(editor_->send(SCI_GETSELECTIONEND, 0, 0));
    }
    void addSelection(int start, int end) override { setSelection(0, start, end); }
    void setSelection(int index, int start, int end) override {
        if (index == 0) editor_->send(SCI_SETSEL, byteOf(start), byteOf(end));
    }
    void removeSelection(int index) override {
        if (index == 0) editor_->send(SCI_SETEMPTYSELECTION, editor_->send(SCI_GETCURRENTPOS, 0, 0), 0);
    }

    QString textAtOffset(int offset, QAccessible::TextBoundaryType boundary, int* startOffset, int* endOffset) const override {
        const QString all = fullText();
        offset = qBound(0, offset, qMax(0, all.size() - 1 + (all.isEmpty() ? 0 : 1)));
        int s = offset, e = offset;
        switch (boundary) {
            case QAccessible::CharBoundary:
                e = qMin(all.size(), offset + 1);
                break;
            case QAccessible::WordBoundary: {
                const intptr_t b = byteOf(offset);
                s = charOf(editor_->send(SCI_WORDSTARTPOSITION, static_cast<uintptr_t>(b), 1));
                e = charOf(editor_->send(SCI_WORDENDPOSITION, static_cast<uintptr_t>(b), 1));
                if (e <= s) e = qMin(all.size(), s + 1);
                break;
            }
            case QAccessible::SentenceBoundary:
            case QAccessible::ParagraphBoundary:
            case QAccessible::LineBoundary: {
                const intptr_t b = byteOf(offset);
                const intptr_t line = editor_->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(b), 0);
                s = charOf(editor_->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line), 0));
                e = charOf(editor_->send(SCI_GETLINEENDPOSITION, static_cast<uintptr_t>(line), 0));
                if (line + 1 < editor_->send(SCI_GETLINECOUNT, 0, 0)) e = charOf(editor_->send(SCI_POSITIONFROMLINE, static_cast<uintptr_t>(line + 1), 0));
                break;
            }
            case QAccessible::NoBoundary:
                s = 0;
                e = all.size();
                break;
        }
        *startOffset = s;
        *endOffset = e;
        return all.mid(s, e - s);
    }
    QString textBeforeOffset(int offset, QAccessible::TextBoundaryType boundary, int* startOffset, int* endOffset) const override {
        int s = 0, e = 0;
        textAtOffset(offset, boundary, &s, &e);
        if (s <= 0) { *startOffset = *endOffset = 0; return QString(); }
        return textAtOffset(s - 1, boundary, startOffset, endOffset);
    }
    QString textAfterOffset(int offset, QAccessible::TextBoundaryType boundary, int* startOffset, int* endOffset) const override {
        int s = 0, e = 0;
        textAtOffset(offset, boundary, &s, &e);
        if (e >= characterCount()) { *startOffset = *endOffset = characterCount(); return QString(); }
        return textAtOffset(e, boundary, startOffset, endOffset);
    }

    int offsetAtPoint(const QPoint& point) const override {
        const QPoint local = editor_->mapFromGlobal(point);
        return charOf(editor_->send(SCI_POSITIONFROMPOINTCLOSE, local.x(), local.y()));
    }
    QRect characterRect(int offset) const override {
        const intptr_t b = byteOf(offset);
        const int x = static_cast<int>(editor_->send(SCI_POINTXFROMPOSITION, 0, b));
        const int y = static_cast<int>(editor_->send(SCI_POINTYFROMPOSITION, 0, b));
        const int h = static_cast<int>(editor_->send(SCI_TEXTHEIGHT, static_cast<uintptr_t>(editor_->send(SCI_LINEFROMPOSITION, static_cast<uintptr_t>(b), 0)), 0));
        return QRect(editor_->mapToGlobal(QPoint(x, y)), QSize(8, h));
    }
    void scrollToSubstring(int startIndex, int) override {
        editor_->send(SCI_GOTOPOS, byteOf(startIndex), 0);
        editor_->send(SCI_SCROLLCARET, 0, 0);
    }

    // ---- edição
    void deleteText(int startOffset, int endOffset) override {
        if (editor_->send(SCI_GETREADONLY, 0, 0)) return;
        editor_->send(SCI_SETTARGETRANGE, byteOf(startOffset), byteOf(endOffset));
        editor_->send(SCI_REPLACETARGET, 0, reinterpret_cast<intptr_t>(""));
    }
    void insertText(int offset, const QString& text) override {
        if (editor_->send(SCI_GETREADONLY, 0, 0)) return;
        const QByteArray utf8 = text.toUtf8();
        editor_->send(SCI_INSERTTEXT, byteOf(offset), reinterpret_cast<intptr_t>(utf8.constData()));
    }
    void replaceText(int startOffset, int endOffset, const QString& text) override {
        if (editor_->send(SCI_GETREADONLY, 0, 0)) return;
        const QByteArray utf8 = text.toUtf8();
        editor_->send(SCI_SETTARGETRANGE, byteOf(startOffset), byteOf(endOffset));
        editor_->send(SCI_REPLACETARGET, static_cast<uintptr_t>(utf8.size()), reinterpret_cast<intptr_t>(utf8.constData()));
    }

private:
    QByteArray bytes() const {
        const intptr_t n = editor_->send(SCI_GETLENGTH, 0, 0);
        QByteArray b(static_cast<int>(n), '\0');
        editor_->send(SCI_GETTEXT, static_cast<uintptr_t>(n) + 1, reinterpret_cast<intptr_t>(b.data()));
        return b;
    }
    QString fullText() const { return QString::fromUtf8(bytes()); }
    int charOf(intptr_t bytePos) const { return QString::fromUtf8(bytes().left(static_cast<int>(bytePos))).size(); }
    uintptr_t byteOf(int charOffset) const { return static_cast<uintptr_t>(fullText().left(charOffset).toUtf8().size()); }

    ScintillaEditBase* editor_;
};

QAccessibleInterface* factory(const QString&, QObject* object) {
    if (auto* editor = qobject_cast<ScintillaEditBase*>(object)) return new EditorAccessible(editor);
    return nullptr;
}

}  // namespace

namespace QuillAccessibility {

void notify(ScintillaEditBase* editor, const Scintilla::NotificationData* n) {
    if (!editor || !n || !QAccessible::isActive()) return;
    auto units = [editor](intptr_t bytePos) { return static_cast<int>(editor->send(SCI_COUNTCODEUNITS, 0, bytePos)); };
    const int code = static_cast<int>(n->nmhdr.code);
    if (code == SCN_MODIFIED) {
        const unsigned long type = static_cast<unsigned long>(n->modificationType);
        if ((type & SC_MOD_INSERTTEXT) && n->text) {
            QAccessibleTextInsertEvent event(editor, units(n->position), QString::fromUtf8(n->text, static_cast<int>(n->length)));
            QAccessible::updateAccessibility(&event);
        } else if ((type & SC_MOD_DELETETEXT) && n->text) {
            QAccessibleTextRemoveEvent event(editor, units(n->position), QString::fromUtf8(n->text, static_cast<int>(n->length)));
            QAccessible::updateAccessibility(&event);
        }
    } else if (code == SCN_UPDATEUI && (static_cast<unsigned long>(n->updated) & SC_UPDATE_SELECTION)) {
        const int caret = units(editor->send(SCI_GETCURRENTPOS, 0, 0));
        if (!editor->send(SCI_GETSELECTIONEMPTY, 0, 0)) {
            QAccessibleTextSelectionEvent selection(editor, units(editor->send(SCI_GETSELECTIONSTART, 0, 0)), units(editor->send(SCI_GETSELECTIONEND, 0, 0)));
            QAccessible::updateAccessibility(&selection);
        }
        QAccessibleTextCursorEvent cursor(editor, caret);
        QAccessible::updateAccessibility(&cursor);
    }
}

void install() {
    static bool done = false;
    if (done) return;
    done = true;
    QAccessible::installFactory(factory);
}

}  // namespace QuillAccessibility

#include "MainWindow.h"

#include <QAbstractItemView>
#include <QDockWidget>
#include <QTabBar>
#include <QTabWidget>

// Painéis acoplados e barras de abas ganham o nome do título, para o leitor de tela anunciar onde o foco está.
void MainWindow::applyAccessibleNames() {
    for (QDockWidget* dock : findChildren<QDockWidget*>()) {
        if (QWidget* inner = dock->widget()) {
            const QString title = dock->windowTitle();
            if (inner->accessibleName().isEmpty()) inner->setAccessibleName(title);
            for (QWidget* child : inner->findChildren<QWidget*>()) {
                if (child->accessibleName().isEmpty() && child->objectName().isEmpty() && (qobject_cast<QAbstractItemView*>(child))) child->setAccessibleName(title);
            }
            connect(dock, &QDockWidget::windowTitleChanged, inner, [inner](const QString& t) { inner->setAccessibleName(t); });
        }
    }
    for (QTabWidget* tabs : findChildren<QTabWidget*>()) {
        tabs->tabBar()->setAccessibleName(tr("Document tabs"));
    }
}
