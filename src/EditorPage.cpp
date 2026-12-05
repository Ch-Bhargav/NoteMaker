#include "MainWindow.h"

QTextDocument *MainWindow::doc() {
    return richNote ? rich->document() : editor->document();
}

void MainWindow::buildEditor() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    noteTitle = new QLabel;
    noteTitle->setTextFormat(Qt::PlainText);
    noteTitle->setObjectName("heading");
    layout->setContentsMargins(0, 0, 0, 0);
    status = new QLabel;
    status->setObjectName("status");
    status->setAlignment(Qt::AlignRight);

    // Hidden until Find and Replace is chosen.
    findBar = new QWidget;
    auto *search = new QHBoxLayout(findBar);
    search->setContentsMargins(0, 0, 0, 0);
    findBox = new QLineEdit;
    findBox->setPlaceholderText("Find");
    search->addWidget(findBox);
    auto *findNext = button("Find Next", search);
    replaceBox = new QLineEdit;
    replaceBox->setPlaceholderText("Replace with");
    search->addWidget(replaceBox);
    auto *replace = button("Replace", search);
    auto *replaceAll = button("Replace All", search);
    auto *done = button("Done", search);
    findBar->hide();

    editor = new CodeEditor;
    layout->addWidget(noteTitle);
    layout->addWidget(findBar);
    rich = new RichEditor;
    editors = new QStackedWidget;
    editors->addWidget(editor);
    editors->addWidget(rich);
    layout->addWidget(editors);
    layout->addWidget(status);
    rich->document()->setDocumentMargin(24);
    connect(editor, &QPlainTextEdit::textChanged, this,
            [this] { updateStatus(); });
    connect(rich, &QTextEdit::textChanged, this, [this] { updateStatus(); });
    pages->addWidget(page);

    connect(findNext, &QPushButton::clicked, this, [this] { find(); });
    connect(findBox, &QLineEdit::returnPressed, this, [this] { find(); });
    connect(replace, &QPushButton::clicked, this, [this] { replaceOne(); });
    connect(replaceAll, &QPushButton::clicked, this,
            [this] { replaceEvery(); });
    auto closeFind = [this] {
        findBar->hide();
        withEditor([](auto *e) { e->setFocus(); });
    };
    connect(done, &QPushButton::clicked, this, closeFind);
    auto *escape = new QShortcut(QKeySequence(Qt::Key_Escape), page);
    connect(escape, &QShortcut::activated, this, closeFind);
    for (QTextDocument *d : {editor->document(), rich->document()}) {
        connect(d, &QTextDocument::modificationChanged, this,
                [this](bool) { updateTitle(); });
    }
}

// Asks who is saving. Returns an empty string if cancelled.
// The last author used is filled in, so Enter accepts it.
std::string MainWindow::askAuthor() {
    if (lastAuthor.isEmpty()) lastAuthor = qEnvironmentVariable("USER");
    bool ok = false;
    const QString author = QInputDialog::getText(
        this, "Save Note", "Author:", QLineEdit::Normal, lastAuthor, &ok)
        .trimmed();
    if (!ok) return {};
    if (author.isEmpty()) {
        QMessageBox::warning(this, "Not saved", "Please enter an author name.");
        return {};
    }
    lastAuthor = author;
    return author.toStdString();
}

bool MainWindow::isRich(const QString &name) {
    return name.endsWith(".note", Qt::CaseInsensitive);
}

bool MainWindow::isHtml(const QString &text) {
    return text.startsWith("<!DOCTYPE HTML", Qt::CaseInsensitive);
}

void MainWindow::openNote(const std::string &name) {
    guard([&] {
        const std::string text = store.load(folder, name);
        note = name;
        galleryFolder = folder;
        terminal->setDirectory(
            QString::fromStdString(store.pathOf(folder).u8string()));
        richNote = isRich(str(name));
        const QString content = QString::fromStdString(text);
        if (richNote) {
            rich->clear();
            rich->setCurrentCharFormat(QTextCharFormat());
            if (isHtml(content)) rich->setHtml(content);
            else rich->setPlainText(content);
            editors->setCurrentWidget(rich);
        } else {
            const QString lower = str(name).toLower();
            static_cast<CodeEditor *>(editor)->setLanguage(
                NoteStore::hasFormat(name)
                    ? lower.mid(lower.lastIndexOf('.') + 1) : QString());
            editor->setPlainText(content);  // resets undo
            editors->setCurrentWidget(editor);
        }
        doc()->setModified(false);
        updateStatus();
        findBox->clear();
        replaceBox->clear();
        findBar->hide();
        updateTitle();
        pages->setCurrentIndex(1);
        updateActions();
        withEditor([](auto *e) { e->setFocus(); });
    });
}

void MainWindow::updateTitle() {
    noteTitle->setText(str(folder) + " / " + str(note) +
                       (doc()->isModified() ? "  •  Unsaved" : ""));
}

void MainWindow::updateStatus() {
    const QString text =
        richNote ? rich->toPlainText() : editor->toPlainText();
    int words = 0;
    bool inWord = false;
    for (const QChar c : text) {
        if (c.isSpace()) inWord = false;
        else if (!inWord) { inWord = true; ++words; }
    }
    status->setText(QString("Words: %1    Characters: %2")
                        .arg(words).arg(text.size()));
}

bool MainWindow::save() {
    const std::string author = askAuthor();
    if (author.empty()) return false;
    bool saved = false;
    guard([&] {
        const QString content =
            richNote ? rich->toHtml() : editor->toPlainText();
        store.save(folder, note, content.toStdString(), author);
        doc()->setModified(false);
        dropDraft();
        updateTitle();
        saved = true;
    });
    return saved;
}

// Returns false if the user wants to stay on the note.
bool MainWindow::mayLeaveNote() {
    if (!doc()->isModified()) return true;
    const auto answer = QMessageBox::question(
        this, "Unsaved changes", "Save changes to this note?",
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel,
        QMessageBox::Save);
    if (answer == QMessageBox::Save) return save();
    if (answer != QMessageBox::Discard) return false;
    doc()->setModified(false);
    dropDraft();
    return true;
}

// Case-insensitive, wraps around to the top.
bool MainWindow::find() {
    const QString term = findBox->text();
    if (term.isEmpty()) return false;
    return withEditor([&](auto *e) {
        if (e->find(term)) return true;
        e->moveCursor(QTextCursor::Start);
        return e->find(term);
    });
}

void MainWindow::replaceOne() {
    QTextCursor cursor = withEditor([](auto *e) { return e->textCursor(); });
    if (cursor.hasSelection() &&
        cursor.selectedText().compare(findBox->text(),
                                      Qt::CaseInsensitive) == 0) {
        cursor.insertText(replaceBox->text());
    }
    find();
}

// One Undo reverts the whole Replace All.
void MainWindow::replaceEvery() {
    const QString term = findBox->text();
    if (term.isEmpty()) return;
    QTextCursor group(doc());
    group.beginEditBlock();
    QTextCursor match = doc()->find(term);
    while (!match.isNull()) {
        match.insertText(replaceBox->text());
        match = doc()->find(term, match);
    }
    group.endEditBlock();
}
