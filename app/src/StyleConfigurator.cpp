// Configurador de estilos.
//
// SPDX-License-Identifier: GPL-3.0-or-later
#include "StyleConfigurator.h"

#include "Themes.h"

#include <QCheckBox>
#include <QColor>
#include <QColorDialog>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QFileInfo>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPushButton>
#include <QVBoxLayout>

#include <pugixml.hpp>

#include <memory>

namespace StyleConfigurator {

std::string userThemeFolder() { return (QDir::homePath() + QStringLiteral("/.local/share/quill/themes")).toStdString(); }

namespace {

void writeValues(pugi::xml_node node, const StyleValues& v) {
    auto set = [&node](const char* name, const std::string& value) {
        pugi::xml_attribute a = node.attribute(name);
        if (!a) a = node.append_attribute(name);
        a.set_value(value.c_str());
    };
    if (!v.foreground.empty()) set("fgColor", v.foreground);
    if (!v.background.empty()) set("bgColor", v.background);
    set("fontStyle", std::to_string(v.fontStyle));
    set("fontName", v.fontName);
    set("fontSize", v.fontSize);
}

StyleValues readValues(pugi::xml_node node) {
    StyleValues v;
    v.foreground = node.attribute("fgColor").as_string();
    v.background = node.attribute("bgColor").as_string();
    v.fontStyle = node.attribute("fontStyle").as_int();
    v.fontName = node.attribute("fontName").as_string();
    v.fontSize = node.attribute("fontSize").as_string();
    return v;
}

pugi::xml_node findStyle(pugi::xml_document& doc, const std::string& lexer, int styleId, const std::string& widgetName) {
    const pugi::xml_node root = doc.child("NotepadPlus");
    if (lexer.empty()) {
        for (const pugi::xml_node w : root.child("GlobalStyles").children("WidgetStyle")) {
            if (widgetName == w.attribute("name").as_string()) return w;
        }
        return {};
    }
    for (const pugi::xml_node type : root.child("LexerStyles").children("LexerType")) {
        if (lexer != type.attribute("name").as_string()) continue;
        for (const pugi::xml_node w : type.children("WordsStyle")) {
            if (w.attribute("styleID").as_int() == styleId) return w;
        }
    }
    return {};
}

std::string themeName(const std::string& path) { return QFileInfo(QString::fromStdString(path)).completeBaseName().toStdString(); }

std::string saveDocument(pugi::xml_document& doc, const std::string& sourcePath) {
    QDir().mkpath(QString::fromStdString(userThemeFolder()));
    const std::string target = userThemeFolder() + "/" + themeName(sourcePath) + ".xml";
    doc.save_file(target.c_str(), "    ", pugi::format_default, pugi::encoding_utf8);
    return target;
}

}  // namespace

bool saveEditedStyle(const std::string& sourceTheme, const std::string& lexer, int styleId, const std::string& widgetName,
                     const StyleValues& values, std::string& savedPath) {
    pugi::xml_document doc;
    if (!doc.load_file(sourceTheme.c_str())) return false;
    pugi::xml_node node = findStyle(doc, lexer, styleId, widgetName);
    if (!node) return false;
    writeValues(node, values);
    savedPath = saveDocument(doc, sourceTheme);
    return true;
}

void showDialog(QWidget* parent, const std::string& currentTheme, const std::function<void(const std::string&)>& applied) {
    QDialog* dialog = new QDialog(parent);
    dialog->setAttribute(Qt::WA_DeleteOnClose);
    dialog->setWindowTitle(QObject::tr("Style Configurator"));
    dialog->resize(760, 460);

    // Estado: o tema aberto na memória e o nó em edição.
    struct State {
        pugi::xml_document doc;
        std::string path;
        pugi::xml_node current;
        bool changed = false;
        bool loading = false;
    };
    auto state = std::make_shared<State>();

    QVBoxLayout* root = new QVBoxLayout(dialog);
    QComboBox* themes = new QComboBox(dialog);
    themes->setObjectName("styleThemes");
    for (const std::string& name : Themes::names()) themes->addItem(QString::fromStdString(name));
    QHBoxLayout* top = new QHBoxLayout;
    top->addWidget(new QLabel(QObject::tr("Select theme:"), dialog));
    top->addWidget(themes, 1);
    root->addLayout(top);

    QListWidget* languages = new QListWidget(dialog);
    languages->setObjectName("styleLanguages");
    QListWidget* styles = new QListWidget(dialog);
    styles->setObjectName("styleStyles");
    QWidget* editor = new QWidget(dialog);
    QFormLayout* form = new QFormLayout(editor);
    QPushButton* foreground = new QPushButton(editor);
    QPushButton* background = new QPushButton(editor);
    foreground->setObjectName("styleForeground");
    background->setObjectName("styleBackground");
    QCheckBox* bold = new QCheckBox(QObject::tr("Bold"), editor);
    QCheckBox* italic = new QCheckBox(QObject::tr("Italic"), editor);
    QCheckBox* underline = new QCheckBox(QObject::tr("Underline"), editor);
    QLineEdit* fontName = new QLineEdit(editor);
    QLineEdit* fontSize = new QLineEdit(editor);
    form->addRow(QObject::tr("Foreground colour"), foreground);
    form->addRow(QObject::tr("Background colour"), background);
    form->addRow(bold);
    form->addRow(italic);
    form->addRow(underline);
    form->addRow(QObject::tr("Font name"), fontName);
    form->addRow(QObject::tr("Font size"), fontSize);
    editor->setEnabled(false);

    QHBoxLayout* middle = new QHBoxLayout;
    middle->addWidget(languages, 1);
    middle->addWidget(styles, 1);
    middle->addWidget(editor, 1);
    root->addLayout(middle, 1);

    QPushButton* save = new QPushButton(QObject::tr("Save && Close"), dialog);
    QPushButton* cancel = new QPushButton(QObject::tr("Cancel"), dialog);
    QHBoxLayout* buttons = new QHBoxLayout;
    buttons->addStretch();
    buttons->addWidget(save);
    buttons->addWidget(cancel);
    root->addLayout(buttons);

    auto paintButton = [](QPushButton* b, const std::string& hex) {
        const QColor c("#" + QString::fromStdString(hex));
        b->setText(QString::fromStdString(hex));
        b->setStyleSheet(c.isValid() ? QString("background-color: %1; color: %2;").arg(c.name(), c.lightness() < 128 ? "white" : "black") : QString());
    };

    auto pushToNode = [=]() {
        if (state->loading || !state->current) return;
        StyleValues v = readValues(state->current);
        v.fontStyle = (bold->isChecked() ? 1 : 0) | (italic->isChecked() ? 2 : 0) | (underline->isChecked() ? 4 : 0);
        v.fontName = fontName->text().toStdString();
        v.fontSize = fontSize->text().toStdString();
        writeValues(state->current, v);
        state->changed = true;
    };

    auto showNode = [=](pugi::xml_node node) {
        state->loading = true;
        state->current = node;
        editor->setEnabled(static_cast<bool>(node));
        if (node) {
            const StyleValues v = readValues(node);
            paintButton(foreground, v.foreground);
            paintButton(background, v.background);
            bold->setChecked(v.fontStyle & 1);
            italic->setChecked(v.fontStyle & 2);
            underline->setChecked(v.fontStyle & 4);
            fontName->setText(QString::fromStdString(v.fontName));
            fontSize->setText(QString::fromStdString(v.fontSize));
        }
        state->loading = false;
    };

    auto loadTheme = [=](const QString& name) {
        state->path = Themes::pathFor(name.toStdString());
        state->doc.reset();
        state->doc.load_file(state->path.c_str());
        state->current = {};
        state->changed = false;
        languages->clear();
        styles->clear();
        showNode({});
        languages->addItem(QObject::tr("Global Styles"));
        const pugi::xml_node root2 = state->doc.child("NotepadPlus");
        for (const pugi::xml_node type : root2.child("LexerStyles").children("LexerType")) {
            languages->addItem(QString::fromUtf8(type.attribute("name").as_string()));
        }
    };

    QObject::connect(languages, &QListWidget::currentRowChanged, dialog, [=](int row) {
        styles->clear();
        showNode({});
        if (row < 0) return;
        const pugi::xml_node root2 = state->doc.child("NotepadPlus");
        if (row == 0) {
            for (const pugi::xml_node w : root2.child("GlobalStyles").children("WidgetStyle")) styles->addItem(QString::fromUtf8(w.attribute("name").as_string()));
        } else {
            const std::string lexer = languages->item(row)->text().toStdString();
            for (const pugi::xml_node type : root2.child("LexerStyles").children("LexerType")) {
                if (lexer != type.attribute("name").as_string()) continue;
                for (const pugi::xml_node w : type.children("WordsStyle")) {
                    QListWidgetItem* item = new QListWidgetItem(QString::fromUtf8(w.attribute("name").as_string()), styles);
                    item->setData(Qt::UserRole, w.attribute("styleID").as_int());
                }
            }
        }
    });
    QObject::connect(styles, &QListWidget::currentRowChanged, dialog, [=](int row) {
        if (row < 0) { showNode({}); return; }
        const pugi::xml_node root2 = state->doc.child("NotepadPlus");
        const int langRow = languages->currentRow();
        if (langRow == 0) {
            showNode(findStyle(state->doc, "", 0, styles->item(row)->text().toStdString()));
        } else {
            showNode(findStyle(state->doc, languages->item(langRow)->text().toStdString(), styles->item(row)->data(Qt::UserRole).toInt(), ""));
        }
        (void)root2;
    });
    auto pickColor = [=](QPushButton* button, const char* attribute) {
        if (!state->current) return;
        const QColor start("#" + QString(state->current.attribute(attribute).as_string()));
        const QColor chosen = QColorDialog::getColor(start.isValid() ? start : Qt::white, dialog, QObject::tr("Colour"));
        if (!chosen.isValid()) return;
        const std::string hex = chosen.name().mid(1).toUpper().toStdString();
        pugi::xml_attribute a = state->current.attribute(attribute);
        if (!a) a = state->current.append_attribute(attribute);
        a.set_value(hex.c_str());
        state->changed = true;
        paintButton(button, hex);
    };
    QObject::connect(foreground, &QPushButton::clicked, dialog, [=]() { pickColor(foreground, "fgColor"); });
    QObject::connect(background, &QPushButton::clicked, dialog, [=]() { pickColor(background, "bgColor"); });
    for (QCheckBox* box : {bold, italic, underline}) QObject::connect(box, &QCheckBox::toggled, dialog, [=](bool) { pushToNode(); });
    QObject::connect(fontName, &QLineEdit::textEdited, dialog, [=](const QString&) { pushToNode(); });
    QObject::connect(fontSize, &QLineEdit::textEdited, dialog, [=](const QString&) { pushToNode(); });
    QObject::connect(themes, &QComboBox::currentTextChanged, dialog, [=](const QString& name) { loadTheme(name); });
    QObject::connect(cancel, &QPushButton::clicked, dialog, &QDialog::reject);
    QObject::connect(save, &QPushButton::clicked, dialog, [=]() {
        if (state->changed) {
            const std::string savedPath = saveDocument(state->doc, state->path);
            if (applied) applied(savedPath);
        } else if (applied) {
            applied(state->path);  // só trocou de tema
        }
        dialog->accept();
    });

    const int index = themes->findText(QString::fromStdString(themeName(currentTheme)));
    if (index >= 0) themes->setCurrentIndex(index);
    loadTheme(themes->currentText());
    dialog->show();
}

}  // namespace StyleConfigurator
