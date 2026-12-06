#include "MainWindow.h"

// Copies the open plain note into a new .note. The original is kept.
void MainWindow::convertToRich() {
    QString base = str(note);
    if (NoteStore::hasFormat(note)) base.truncate(base.lastIndexOf('.'));
    const std::string target = (base + ".note").toStdString();
    guard([&] {
        if (store.exists(folder, target))
            throw std::runtime_error(target + " already exists here.");
        const std::string author = askAuthor();
        if (author.empty()) return;
        QTextDocument converter;
        converter.setDefaultFont(rich->font());
        converter.setPlainText(editor->toPlainText());
        store.save(folder, target, converter.toHtml().toStdString(), author);
        doc()->setModified(false);  // unsaved edits are in the new note
        const int original = tabBar->currentIndex();
        forwardStack.clear();
        openNote(target);
        closeTabAt(original);  // the new .note replaces the plain tab
        writeDraft();
    });
}

// The font changes how notes look; the files stay plain text.
// Title, Subtitle and Body apply to whole paragraphs.
void MainWindow::applyStyle(int size, int weight) {
    QTextCursor cursor = rich->textCursor();
    QTextCursor whole = cursor;
    whole.setPosition(cursor.selectionStart());
    whole.movePosition(QTextCursor::StartOfBlock);
    const int start = whole.position();
    whole.setPosition(cursor.selectionEnd());
    whole.movePosition(QTextCursor::EndOfBlock);
    whole.setPosition(start, QTextCursor::KeepAnchor);

    QTextCharFormat format;
    format.setFontPointSize(size);
    format.setFontWeight(weight);
    whole.beginEditBlock();
    whole.mergeCharFormat(format);
    whole.mergeBlockCharFormat(format);
    whole.endEditBlock();
    rich->mergeCurrentCharFormat(format);
}

// Choosing the same list type again turns the list off.
void MainWindow::toggleList(QTextListFormat::Style style) {
    QTextCursor cursor = rich->textCursor();
    QTextList *current = cursor.currentList();
    cursor.beginEditBlock();
    if (current && current->format().style() == style) {
        QTextCursor each = cursor;
        each.setPosition(cursor.selectionStart());
        const int end = cursor.selectionEnd();
        do {
            if (QTextList *list = each.currentList()) {
                list->remove(each.block());
                QTextBlockFormat format = each.blockFormat();
                format.setIndent(0);
                each.setBlockFormat(format);
            }
        } while (each.movePosition(QTextCursor::NextBlock) &&
                 each.position() <= end);
    } else {
        cursor.createList(style);
    }
    cursor.endEditBlock();
}

void MainWindow::toggle(bool on, void (QTextCharFormat::*set)(bool)) {
    QTextCharFormat format;
    (format.*set)(on);
    rich->mergeCurrentCharFormat(format);
}

void MainWindow::buildRichMenus(QMenu *format) {
    format->addSeparator();
    QMenu *style = format->addMenu("Style");
    richItem(style, "Title", QKeySequence("Ctrl+Alt+1"),
             [this] { applyStyle(RichEditor::kTitle, QFont::Bold); });
    richItem(style, "Subtitle", QKeySequence("Ctrl+Alt+2"),
             [this] { applyStyle(RichEditor::kSubtitle, QFont::DemiBold); });
    richItem(style, "Body", QKeySequence("Ctrl+Alt+0"),
             [this] { applyStyle(RichEditor::kBody, QFont::Normal); });

    QMenu *align = format->addMenu("Align");
    auto aligner = [this](Qt::Alignment a) {
        return [this, a] { rich->setAlignment(a); };
    };
    richItem(align, "Left", QKeySequence("Ctrl+Shift+["),
             aligner(Qt::AlignLeft | Qt::AlignAbsolute));
    richItem(align, "Centre", QKeySequence("Ctrl+Shift+E"),
             aligner(Qt::AlignHCenter));
    richItem(align, "Right", QKeySequence("Ctrl+Shift+]"),
             aligner(Qt::AlignRight | Qt::AlignAbsolute));
    richItem(align, "Justify", QKeySequence("Ctrl+Shift+J"),
             aligner(Qt::AlignJustify));

    QMenu *lists = format->addMenu("List");
    richItem(lists, "Bullet List", QKeySequence("Ctrl+Shift+8"),
             [this] { toggleList(QTextListFormat::ListDisc); });
    richItem(lists, "Numbered List", QKeySequence("Ctrl+Shift+7"),
             [this] { toggleList(QTextListFormat::ListDecimal); });

    format->addSeparator();
    richItem(format, "Bold", QKeySequence::Bold, [this] {
        QTextCharFormat f;
        f.setFontWeight(rich->fontWeight() > QFont::Normal ? QFont::Normal
                                                           : QFont::Bold);
        rich->mergeCurrentCharFormat(f);
    });
    richItem(format, "Italic", QKeySequence::Italic, [this] {
        toggle(!rich->fontItalic(), &QTextCharFormat::setFontItalic);
    });
    richItem(format, "Underline", QKeySequence::Underline, [this] {
        toggle(!rich->fontUnderline(), &QTextCharFormat::setFontUnderline);
    });
    richItem(format, "Strikethrough", QKeySequence("Ctrl+Shift+X"), [this] {
        toggle(!rich->currentCharFormat().fontStrikeOut(),
               &QTextCharFormat::setFontStrikeOut);
    });
    richItem(format, "Text Colour...", QKeySequence(), [this] {
        const QColor colour = QColorDialog::getColor(
            rich->textColor(), this, "Text Colour",
            QColorDialog::DontUseNativeDialog);
        if (colour.isValid()) rich->setTextColor(colour);
    });
}

// Formatting buttons beside navigation, shown only for rich notes.
void MainWindow::buildFormatBar() {
    richBar << navBar->addSeparator();
    auto dropdown = [this](const QString &title, int first, int count) {
        auto *button = new QToolButton;
        button->setText(title + " ▾");
        button->setPopupMode(QToolButton::InstantPopup);
        auto *menu = new QMenu(button);
        menu->addActions(richActs.mid(first, count));
        button->setMenu(menu);
        richBar << navBar->addWidget(button);
    };
    dropdown("Style", 0, 3);
    dropdown("Align", 3, 4);
    dropdown("List", 7, 2);
    const char *shortNames[] = {"B", "I", "U"};
    for (int i = 0; i < 3; ++i) {
        QAction *action = richActs[9 + i];
        action->setIconText(shortNames[i]);
        navBar->addAction(action);
        richBar << action;
        QWidget *button = navBar->widgetForAction(action);
        QFont font = button->font();
        font.setBold(i == 0);
        font.setItalic(i == 1);
        font.setUnderline(i == 2);
        button->setFont(font);
    }
}

QList<QPlainTextEdit *> MainWindow::codeEditors() const {
    QList<QPlainTextEdit *> list{placeholder.codeEd};
    for (const Tab &t : tabs) list << t.codeEd;
    return list;
}

void MainWindow::applyFont(const QFont &font) {
    for (QPlainTextEdit *e : codeEditors()) e->setFont(font);
    QSettings("NoteMaker", "NoteMaker").setValue("font", font.toString());
}

void MainWindow::loadFont() {
    QFont font;
    const QString saved =
        QSettings("NoteMaker", "NoteMaker").value("font").toString();
    if (!saved.isEmpty() && font.fromString(saved))
        for (QPlainTextEdit *e : codeEditors()) e->setFont(font);
}

// In a rich note, font changes affect only the selected text.
void MainWindow::chooseFont() {
    const bool inNote = pages->currentIndex() == 1 && richNote;
    bool ok = false;
    const QFont font = QFontDialog::getFont(
        &ok, inNote ? rich->currentFont() : editor->font(), this, "Font",
        QFontDialog::DontUseNativeDialog);
    if (!ok) return;
    if (!inNote) return applyFont(font);
    QTextCharFormat format;
    format.setFont(font, QTextCharFormat::FontPropertiesSpecifiedOnly);
    rich->mergeCurrentCharFormat(format);
}

void MainWindow::defaultFont() {
    if (pages->currentIndex() == 1 && richNote) {
        QTextCharFormat plain;
        plain.setFontPointSize(RichEditor::kBody);
        rich->setCurrentCharFormat(plain);
    } else {
        applyFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    }
}

void MainWindow::resizeFont(int step) {
    if (pages->currentIndex() == 1 && richNote) {
        const int now = qRound(rich->currentCharFormat().fontPointSize());
        QTextCharFormat format;
        format.setFontPointSize(
            qBound(8, (now > 0 ? now : RichEditor::kBody) + step, 72));
        rich->mergeCurrentCharFormat(format);
        return;
    }
    QFont font = editor->font();
    const int size = font.pointSize() > 0 ? font.pointSize() : 12;
    font.setPointSize(qBound(8, size + step, 48));
    applyFont(font);
}
