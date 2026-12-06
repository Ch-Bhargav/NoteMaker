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
    layout->setSpacing(0);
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
    rich = new RichEditor;
    editors = new QStackedWidget;
    editors->addWidget(editor);
    editors->addWidget(rich);
    wireEditors(editor, rich);
    placeholder.editors = editors;
    placeholder.codeEd = editor;
    placeholder.richEd = rich;
    tabStack = new QStackedWidget;
    tabStack->addWidget(editors);
    layout->addWidget(noteTitle);
    layout->addWidget(findBar);
    layout->addWidget(tabStack);
    layout->addWidget(status);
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
}

// Hooks one pair of editors up to the status line and tab titles.
void MainWindow::wireEditors(QPlainTextEdit *plain, QTextEdit *formatted) {
    formatted->document()->setDocumentMargin(24);
    connect(plain, &QPlainTextEdit::textChanged, this,
            [this] { updateStatus(); });
    connect(formatted, &QTextEdit::textChanged, this,
            [this] { updateStatus(); });
    for (QTextDocument *d : {plain->document(), formatted->document()}) {
        connect(d, &QTextDocument::modificationChanged, this,
                [this](bool) { updateTitle(); });
    }
}

bool MainWindow::isDirty(const Tab &t) const {
    return (t.isRich ? t.richEd->document() : t.codeEd->document())
        ->isModified();
}

int MainWindow::addTab(const std::string &f, const std::string &n) {
    Tab t;
    t.folder = f;
    t.note = n;
    t.isRich = isRich(str(n));
    auto *plain = new CodeEditor;
    t.richEd = new RichEditor;
    t.codeEd = plain;
    t.editors = new QStackedWidget;
    t.editors->addWidget(plain);
    t.editors->addWidget(t.richEd);
    QFont font;
    const QString saved =
        QSettings("NoteMaker", "NoteMaker").value("font").toString();
    if (!saved.isEmpty() && font.fromString(saved)) plain->setFont(font);
    wireEditors(plain, t.richEd);
    tabStack->addWidget(t.editors);
    tabs.push_back(t);
    switching = true;
    const int at = tabBar->addTab(str(n));
    switching = false;
    auto *close = new QToolButton;
    close->setObjectName("tabClose");
    close->setText("×");
    close->setToolTip("Close tab");
    QStackedWidget *id = t.editors;
    connect(close, &QToolButton::clicked, this, [this, id] {
        for (int i = 0; i < static_cast<int>(tabs.size()); ++i)
            if (tabs[i].editors == id) { closeTabAt(i); return; }
    });
    tabBar->setTabButton(at, QTabBar::RightSide, close);
    tabBar->show();
    return static_cast<int>(tabs.size()) - 1;
}

// Makes a tab the current one. An invalid index selects the empty stand-in.
void MainWindow::selectTab(int index) {
    if (index < 0 || index >= static_cast<int>(tabs.size())) {
        note.clear();
        richNote = false;
        editor = placeholder.codeEd;
        rich = placeholder.richEd;
        editors = placeholder.editors;
        tabStack->setCurrentWidget(editors);
    } else {
        const Tab &t = tabs[index];
        folder = t.folder;
        note = t.note;
        richNote = t.isRich;
        editor = t.codeEd;
        rich = t.richEd;
        editors = t.editors;
        switching = true;
        tabBar->setCurrentIndex(index);
        switching = false;
        tabStack->setCurrentWidget(editors);
        guard([&] {
            terminal->setDirectory(
                QString::fromStdString(store.pathOf(folder).u8string()));
        });
    }
    if (index >= 0 && index < static_cast<int>(tabs.size())) {
        // Reveal the note in the sidebar by opening the folders above it.
        std::string path;
        std::size_t start = 0;
        while (true) {
            const auto slash = folder.find('/', start);
            path = folder.substr(0, slash);
            sidebarOpen.insert(str(path));
            if (slash == std::string::npos) break;
            start = slash + 1;
        }
    }
    refreshSidebar();
    updateTitle();
    updateStatus();
    updateActions();
}

// Returns false if the user cancelled because of unsaved changes.
bool MainWindow::closeTabAt(int index) {
    if (index < 0 || index >= static_cast<int>(tabs.size())) return false;
    if (isDirty(tabs[index])) {
        selectTab(index);
        pages->setCurrentIndex(1);
        if (!mayLeaveNote()) return false;
    }
    const Tab closing = tabs[index];
    tabs.erase(tabs.begin() + index);
    tabStack->removeWidget(closing.editors);
    switching = true;
    tabBar->removeTab(index);
    switching = false;
    closing.editors->deleteLater();
    if (tabs.empty()) {
        tabBar->hide();
        selectTab(-1);
        if (pages->currentIndex() == 1) showLibrary(folder);
    } else {
        selectTab(tabBar->currentIndex());
    }
    writeDraft();
    return true;
}

void MainWindow::moveTab(int step) {
    const int count = static_cast<int>(tabs.size());
    if (count < 2) return;
    selectTab((tabBar->currentIndex() + step + count) % count);
    pages->setCurrentIndex(1);
}

// True if a tab shows this note, or any note inside this folder.
bool MainWindow::noteIsOpen(const std::string &f, const std::string &n) const {
    for (const Tab &t : tabs) {
        if (n.empty() ? (t.folder == f || t.folder.rfind(f + "/", 0) == 0)
                      : (t.folder == f && t.note == n))
            return true;
    }
    return false;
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
        // A note that is already open is simply shown again.
        for (int i = 0; i < static_cast<int>(tabs.size()); ++i) {
            if (tabs[i].folder != folder || tabs[i].note != name) continue;
            selectTab(i);
            pages->setCurrentIndex(1);
            updateActions();
            withEditor([](auto *e) { e->setFocus(); });
            return;
        }
        const std::string text = store.load(folder, name);
        selectTab(addTab(folder, name));
        galleryFolder = folder;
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
    for (int i = 0; i < static_cast<int>(tabs.size()) && i < tabBar->count(); ++i) {
        QString label = str(tabs[i].note);
        label.replace("&", "&&");
        tabBar->setTabText(i, label + (isDirty(tabs[i]) ? "  •" : ""));
        tabBar->setTabToolTip(i, str(tabs[i].folder) + " / " + str(tabs[i].note));
    }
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
        writeDraft();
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
    writeDraft();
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
