#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QColorDialog>
#include <QDate>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QFontDialog>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QSet>
#include <QSettings>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPageSize>
#include <QPdfWriter>
#include <QPrintDialog>
#include <QPrinter>
#include <QProcess>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QShortcut>
#include <QSplitter>
#include <QTextEdit>
#include <QTextList>
#include <memory>
#include <QTimer>
#include <QToolButton>
#include <QStackedWidget>
#include <QTextBlock>
#include <QToolBar>
#include <QTreeWidget>
#include <QStandardPaths>
#include <QTableWidget>
#include <QVBoxLayout>

#include <stdexcept>
#include <vector>

#include "CodeAssist.h"
#include "NoteStore.h"
#include "TerminalPanel.h"

namespace {

QString str(const std::string &s) { return QString::fromStdString(s); }

QPushButton *button(const QString &text, QHBoxLayout *row) {
    auto *b = new QPushButton(text);
    b->setAutoDefault(false);
    row->addWidget(b);
    return b;
}

}  // namespace

// Follows the macOS light or dark setting at launch.
void applyTheme(QApplication &app, bool dark) {
    const QColor window(dark ? "#1e1e22" : "#f5f5f7");
    const QColor surface(dark ? "#28282d" : "#ffffff");
    const QColor text(dark ? "#ececf1" : "#1d1d1f");
    const QColor muted(dark ? "#8e8e99" : "#86868b");
    const QColor line(dark ? "#3a3a42" : "#e2e2e7");
    const QColor hover(dark ? "#34343b" : "#ebebf0");
    const QColor accent(dark ? "#7c8cff" : "#4f5bd5");
    const QColor selected(dark ? "#3b4070" : "#dfe2ff");

    app.setStyle("Fusion");
    QPalette p;
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, surface);
    p.setColor(QPalette::AlternateBase, window);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, surface);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::PlaceholderText, muted);
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::ToolTipBase, surface);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, muted);
    p.setColor(QPalette::Disabled, QPalette::WindowText, muted);
    app.setPalette(p);

    QString css = R"(
        QToolBar { background: @surface; border: 1px solid @line;
                   border-radius: 10px; padding: 4px; spacing: 2px; }
        QToolBar::separator { background: @line; width: 1px; margin: 5px 6px; }
        QToolButton { border: none; border-radius: 6px; padding: 5px 11px;
                      color: @text; background: transparent; }
        QToolButton:hover { background: @hover; }
        QToolButton:pressed { background: @selected; }
        QToolButton:disabled { color: @muted; background: transparent; }
        QToolButton::menu-indicator { image: none; width: 0; }
        QLabel#heading { font-size: 22px; font-weight: 600; padding: 6px 2px; }
        QLabel#status { color: @muted; font-size: 12px; padding: 0 4px; }
        QTreeWidget, QListWidget, QPlainTextEdit, QTextEdit {
            background: @surface; border: 1px solid @line;
            border-radius: 10px; padding: 6px; outline: 0; }
        QTreeView::item { padding: 6px 2px; }
        QTreeView::item:hover, QListView::item:hover { background: @hover; }
        QTreeView::item:selected, QListView::item:selected {
            background: @selected; color: @text; }
        QListView::item { border-radius: 8px; padding: 8px; }
        QHeaderView::section { background: @surface; color: @muted;
            border: none; border-bottom: 1px solid @line; padding: 6px; }
        QLineEdit, QComboBox { background: @surface; border: 1px solid @line;
            border-radius: 6px; padding: 6px 8px; }
        QLineEdit:focus, QComboBox:focus { border: 1px solid @accent; }
        QPushButton { background: @surface; border: 1px solid @line;
            border-radius: 6px; padding: 6px 14px; }
        QPushButton:hover { background: @hover; }
        QPushButton:default { background: @accent; color: white;
            border: 1px solid @accent; }
    )";
    const std::pair<const char *, QColor> names[] = {
        {"@surface", surface}, {"@selected", selected}, {"@accent", accent},
        {"@hover", hover}, {"@muted", muted}, {"@line", line}, {"@text", text}};
    for (const auto &n : names) css.replace(n.first, n.second.name());
    app.setStyleSheet(css);
}

// Icons are drawn here, so the app needs no image files.
QIcon drawIcon(bool isFolder) {
    QPixmap image(128, 128);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    if (isFolder) {
        p.setBrush(QColor("#5a67d8"));
        p.drawRoundedRect(QRectF(10, 22, 52, 36), 9, 9);
        p.drawRoundedRect(QRectF(10, 34, 108, 74), 11, 11);
        p.setBrush(QColor("#8b98ff"));
        p.drawRoundedRect(QRectF(10, 46, 108, 62), 11, 11);
    } else {
        p.setPen(QPen(QColor("#b9bac6"), 3));
        p.setBrush(QColor("#fbfbfd"));
        p.drawRoundedRect(QRectF(26, 12, 76, 104), 10, 10);
        p.setPen(QPen(QColor("#8b98ff"), 6, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(42, 40, 72, 40);
        p.setPen(QPen(QColor("#c4c5d0"), 5, Qt::SolidLine, Qt::RoundCap));
        for (int y : {58, 74, 90}) p.drawLine(42, y, 86, y);
    }
    p.end();
    return QIcon(image);
}

// A plain text editor with line numbers in a left margin.
class CodeEditor : public SmartEditor {
public:
    CodeEditor() {
        setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        gutter = new Gutter(this);
        connect(this, &QPlainTextEdit::blockCountChanged, this,
                [this](int) { updateMargin(); });
        connect(this, &QPlainTextEdit::updateRequest, this,
                [this](const QRect &, int) { gutter->update(); });
        updateMargin();
    }

protected:
    void resizeEvent(QResizeEvent *event) override {
        QPlainTextEdit::resizeEvent(event);
        placeGutter();
    }

    void changeEvent(QEvent *event) override {
        QPlainTextEdit::changeEvent(event);
        if (event->type() == QEvent::FontChange && gutter) updateMargin();
    }

private:
    struct Gutter : QWidget {
        explicit Gutter(CodeEditor *e) : QWidget(e), owner(e) {}
        void paintEvent(QPaintEvent *) override { owner->paintNumbers(); }
        CodeEditor *owner;
    };
    Gutter *gutter = nullptr;

    int gutterWidth() const {
        const int digits = QString::number(qMax(1, blockCount())).size();
        return 16 + fontMetrics().horizontalAdvance('9') * qMax(2, digits);
    }

    void updateMargin() {
        setViewportMargins(gutterWidth(), 0, 0, 0);
        placeGutter();
    }

    void placeGutter() {
        const QRect area = contentsRect();
        gutter->setGeometry(area.left(), area.top(), gutterWidth(),
                            viewport()->height());
    }

    // Draws a number beside each visible line.
    void paintNumbers() {
        QPainter painter(gutter);
        painter.setFont(font());
        painter.setPen(palette().color(QPalette::PlaceholderText));
        for (QTextBlock block = firstVisibleBlock(); block.isValid();
             block = block.next()) {
            const QRectF box =
                blockBoundingGeometry(block).translated(contentOffset());
            if (box.top() > gutter->height()) break;
            painter.drawText(QRectF(0, box.top(), gutter->width() - 8,
                                    fontMetrics().height()),
                             Qt::AlignRight,
                             QString::number(block.blockNumber() + 1));
        }
    }
};

// Editor for .note files, which keep formatting.
class RichEditor : public QTextEdit {
public:
    static constexpr int kBody = 14, kSubtitle = 18, kTitle = 26;

    RichEditor() {
        QFont base = QApplication::font();
        base.setPointSize(kBody);
        setFont(base);
    }

protected:
    // Pressing Enter at the end of a title or subtitle goes back to body text.
    void keyPressEvent(QKeyEvent *event) override {
        const bool leavingHeading =
            (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) &&
            textCursor().atBlockEnd() &&
            currentCharFormat().fontPointSize() >= kSubtitle;
        QTextEdit::keyPressEvent(event);
        if (leavingHeading) {
            QTextCharFormat body;
            body.setFontPointSize(kBody);
            body.setFontWeight(QFont::Normal);
            textCursor().setBlockCharFormat(body);
            setCurrentCharFormat(body);
        }
    }
};

class MainWindow : public QWidget {
public:
    explicit MainWindow(const QString &root) : store(root.toStdString()) {
        setWindowTitle("NoteMaker");
        resize(960, 640);
        restoreGeometry(
            QSettings("NoteMaker", "NoteMaker").value("geometry").toByteArray());
        pages = new QStackedWidget;
        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(16, 12, 16, 12);
        layout->setSpacing(8);
        navBar = new QToolBar;
        layout->addWidget(navBar);
        terminal = new TerminalPanel;
        terminal->setDirectory(root);
        terminal->hide();
        auto *splitter = new QSplitter(Qt::Vertical);
        splitter->addWidget(pages);
        splitter->addWidget(terminal);
        splitter->setStretchFactor(0, 3);
        splitter->setStretchFactor(1, 2);
        splitter->setChildrenCollapsible(false);
        layout->addWidget(splitter, 1);
        buildLibrary();
        buildEditor();
        buildGallery();
        galleryMode = QSettings("NoteMaker", "NoteMaker").value("gallery").toBool();
        seedTemplates();
        buildMenuBar(layout);
        buildFormatBar();
        loadFont();
        connect(pages, &QStackedWidget::currentChanged, this,
                [this](int) { updateActions(); });
        showLibrary();
        updateActions();

        // Unsaved text is copied to a draft file every few seconds.
        draftPath = root + "/.recovery";
        auto *timer = new QTimer(this);
        connect(timer, &QTimer::timeout, this, [this] { writeDraft(); });
        timer->start(3000);
    }

    // The draft holds the folder, the note name, then the unsaved content.
    void writeDraft() {
        if (pages->currentIndex() != 1) return;
        if (!doc()->isModified()) {
            if (draftWritten) dropDraft();  // for example, after Undo
            return;
        }
        const QString content =
            richNote ? rich->toHtml() : editor->toPlainText();
        QSaveFile file(draftPath);
        const QByteArray data =
            (str(folder) + "\n" + str(note) + "\n" + content).toUtf8();
        if (file.open(QIODevice::WriteOnly) && file.write(data) == data.size() &&
            file.commit()) {
            draftWritten = true;
        } else {
            status->setText("Warning: the recovery draft could not be written");
        }
    }

    // Called once at launch, in case the app closed with unsaved text.
    void offerRecovery() {
        QFile file(draftPath);
        if (!file.open(QIODevice::ReadOnly)) return;
        const QString data = QString::fromUtf8(file.readAll());
        file.close();
        const QString inFolder = data.section('\n', 0, 0);
        QString name = data.section('\n', 1, 1);
        const QString content = data.section('\n', 2);
        if (inFolder.isEmpty() || name.isEmpty()) return;

        if (QMessageBox::question(
                this, "Recover unsaved changes",
                "NoteMaker closed before \"" + name + "\" in " + inFolder +
                    " was saved. Recover the unsaved changes?",
                QMessageBox::Yes | QMessageBox::No,
                QMessageBox::Yes) != QMessageBox::Yes) {
            dropDraft();
            return;
        }
        guard([&] {
            folder = inFolder.toStdString();
            if (!store.exists(folder, name.toStdString())) {
                // The note has gone, so rebuild it in Miscellaneous.
                const int dot = NoteStore::hasFormat(name.toStdString())
                                    ? name.lastIndexOf('.') : -1;
                const QString extension = dot < 0 ? QString() : name.mid(dot);
                const QString base = (dot < 0 ? name : name.left(dot)) + " (recovered";
                folder = NoteStore::kMisc;
                name = base + ")" + extension;
                for (int i = 2; store.exists(folder, name.toStdString()); ++i)
                    name = base + " " + QString::number(i) + ")" + extension;
                store.save(folder, name.toStdString(), "", "Recovery");
            }
            openNote(name.toStdString());
            if (pages->currentIndex() != 1) return;  // keep the draft
            if (richNote) rich->setHtml(content);
            else editor->setPlainText(content);
            doc()->setModified(true);
            draftWritten = true;
            updateStatus();
        });
    }

protected:
    void closeEvent(QCloseEvent *event) override {
        if (pages->currentIndex() == 1 && !mayLeaveNote()) event->ignore();
        else event->accept();
        if (event->isAccepted()) {
            QSettings("NoteMaker", "NoteMaker")
                .setValue("geometry", saveGeometry());
        }
    }

private:
    NoteStore store;
    QString draftPath;
    bool draftWritten = false;
    std::string folder, note;  // what is currently open
    QString lastAuthor;
    QStackedWidget *pages;
    struct Place {
        std::string folder, note;  // an empty note means a gallery folder
    };
    std::vector<Place> forwardStack;
    QToolBar *navBar;
    QAction *forwardAct, *homeAct;
    QMenu *templateMenu;
    static constexpr const char *kTemplates = "Templates";
    QTreeWidget *tree;
    QListWidget *gallery;
    QLabel *galleryTitle;
    bool galleryMode = false;
    std::string galleryFolder;  // folder shown in gallery, empty = top level
    QSet<QString> collapsed;  // folders the user has closed
    QLabel *noteTitle, *status;
    QPlainTextEdit *editor;
    RichEditor *rich;
    QStackedWidget *editors;  // plain editor or rich editor
    bool richNote = false;
    QList<QAction *> richActs;  // only for .note files
    QList<QAction *> richBar;   // their toolbar entries

    // Runs the same code on whichever editor is showing.
    template <class F> auto withEditor(F run) {
        return richNote ? run(rich) : run(editor);
    }
    QTextDocument *doc() {
        return richNote ? rich->document() : editor->document();
    }
    QLineEdit *findBox, *replaceBox;
    QWidget *findBar;
    QAction *backAct, *newNoteAct, *newFolderAct, *newTopAct, *saveAct,
        *historyAct, *undoAct, *redoAct, *findAct, *expandAct, *collapseAct, *convertAct,
        *renameAct, *moveAct, *trashAct,
        *searchAct, *pdfAct, *printAct,
        *runAct, *terminalAct;
    TerminalPanel *terminal;
    QActionGroup *viewActs;

    // Runs an action and shows any storage error in a dialog.
    template <class F> void guard(F action) {
        try {
            action();
        } catch (const std::exception &e) {
            QMessageBox::warning(this, "Error", e.what());
        }
    }

    QString askName(const QString &heading) {
        bool ok = false;
        const QString name = QInputDialog::getText(
            this, heading, "Name:", QLineEdit::Normal, "", &ok).trimmed();
        return ok ? name : QString();
    }

    // Adds an action to a menu. Adding it to the window keeps its shortcut live.
    template <class F>
    QAction *addItem(QMenu *menu, const QString &text,
                     const QKeySequence &key, F run) {
        QAction *action = menu->addAction(text);
        action->setShortcut(key);
        addAction(action);
        connect(action, &QAction::triggered, this, run);
        return action;
    }

    // Cut, copy and paste act on whichever text box has the cursor.
    void sendToFocus(const char *slot) {
        if (QWidget *w = QApplication::focusWidget())
            QMetaObject::invokeMethod(w, slot);
    }

    // On macOS this appears in the bar at the top of the screen.
    void buildMenuBar(QVBoxLayout *layout) {
        auto *bar = new QMenuBar;
        layout->setMenuBar(bar);

        QMenu *file = bar->addMenu("File");
        newNoteAct = addItem(file, "New Note", QKeySequence::New, [this] {
            const std::string target = selectedFolder();
            createNote(target.empty() ? std::string(NoteStore::kMisc) : target);
        });
        newFolderAct = addItem(file, "New Folder",
                               QKeySequence("Ctrl+Shift+N"),
                               [this] { createFolder(selectedFolder()); });
        newTopAct = addItem(file, "New Top-Level Folder",
                            QKeySequence("Ctrl+Alt+N"),
                            [this] { createFolder(""); });
        templateMenu = file->addMenu("New from Template");
        fillTemplateMenu();
        connect(templateMenu, &QMenu::aboutToShow, this,
                [this] { fillTemplateMenu(); });
        file->addSeparator();
        renameAct = addItem(file, "Rename...", QKeySequence(),
                            [this] { renameSelected(); });
        moveAct = addItem(file, "Move To...", QKeySequence(),
                          [this] { moveSelected(); });
        trashAct = addItem(file, "Move to Trash", QKeySequence("Ctrl+Backspace"),
                           [this] { trashSelected(); });
        file->addSeparator();
        saveAct = addItem(file, "Save", QKeySequence::Save, [this] { save(); });
        pdfAct = addItem(file, "Export as PDF...", QKeySequence("Ctrl+Alt+P"),
                         [this] { choosePdf(); });
        printAct = addItem(file, "Print...", QKeySequence::Print,
                           [this] { printNote(); });
        historyAct = addItem(file, "History", QKeySequence("Ctrl+Shift+H"),
                             [this] { showHistory(); });

        QMenu *edit = bar->addMenu("Edit");
        undoAct = addItem(edit, "Undo", QKeySequence::Undo,
                          [this] { withEditor([](auto *e) { e->undo(); }); });
        redoAct = addItem(edit, "Redo", QKeySequence::Redo,
                          [this] { withEditor([](auto *e) { e->redo(); }); });
        edit->addSeparator();
        addItem(edit, "Cut", QKeySequence::Cut, [this] { sendToFocus("cut"); });
        addItem(edit, "Copy", QKeySequence::Copy, [this] { sendToFocus("copy"); });
        addItem(edit, "Paste", QKeySequence::Paste,
                [this] { sendToFocus("paste"); });
        addItem(edit, "Select All", QKeySequence::SelectAll,
                [this] { sendToFocus("selectAll"); });
        edit->addSeparator();
        findAct = addItem(edit, "Find and Replace", QKeySequence::Find, [this] {
            findBar->show();
            findBox->setFocus();
            findBox->selectAll();
        });

        edit->addSeparator();
        searchAct = addItem(edit, "Search Library...",
                            QKeySequence("Ctrl+Shift+F"),
                            [this] { searchLibrary(); });

        QMenu *format = bar->addMenu("Format");
        addItem(format, "Font...", QKeySequence("Ctrl+T"),
                [this] { chooseFont(); });
        format->addSeparator();
        addItem(format, "Bigger", QKeySequence("Ctrl+="),
                [this] { resizeFont(1); });
        addItem(format, "Smaller", QKeySequence("Ctrl+-"),
                [this] { resizeFont(-1); });
        addItem(format, "Default Font", QKeySequence("Ctrl+0"),
                [this] { defaultFont(); });
        buildRichMenus(format);
        format->addSeparator();
        convertAct = addItem(format, "Convert to Rich Text", QKeySequence(),
                             [this] { convertToRich(); });

        QMenu *run = bar->addMenu("Run");
        runAct = addItem(run, "Run File", QKeySequence("Ctrl+R"),
                         [this] { runFile(); });
        addItem(run, "Stop", QKeySequence("Ctrl+."), [this] { terminal->stop(); });

        QMenu *view = bar->addMenu("View");
        terminalAct = addItem(view, "Show Terminal", QKeySequence("Ctrl+J"),
                              [this] { toggleTerminal(); });
        view->addSeparator();
        backAct = addItem(view, "Back", QKeySequence("Ctrl+["),
                          [this] { goBack(); });
        forwardAct = addItem(view, "Forward", QKeySequence("Ctrl+]"),
                             [this] { goForward(); });
        homeAct = addItem(view, "Library", QKeySequence("Ctrl+Shift+L"),
                          [this] { goHome(); });
        // The same actions appear as buttons at the top of the window.
        backAct->setIconText("‹ Back");
        forwardAct->setIconText("Forward ›");
        searchAct->setIconText("Search");
        terminalAct->setIconText("Terminal");
        navBar->addActions({backAct, forwardAct, homeAct, searchAct, terminalAct});
        view->addSeparator();
        auto *modes = new QActionGroup(this);
        QAction *asList = addItem(view, "as List", QKeySequence("Ctrl+1"),
                                  [this] { setGalleryMode(false); });
        QAction *asGallery = addItem(view, "as Gallery", QKeySequence("Ctrl+2"),
                                     [this] { setGalleryMode(true); });
        for (QAction *a : {asList, asGallery}) {
            a->setCheckable(true);
            modes->addAction(a);
        }
        (galleryMode ? asGallery : asList)->setChecked(true);
        viewActs = modes;
        view->addSeparator();
        expandAct = addItem(view, "Expand All Folders", QKeySequence(),
                            [this] { tree->expandAll(); });
        collapseAct = addItem(view, "Collapse All Folders", QKeySequence(),
                              [this] { tree->collapseAll(); });
    }

    // Greys out whatever does not apply to the current screen.
    void updateActions() {
        const bool editing = pages->currentIndex() == 1;
        const bool listing = pages->currentIndex() == 0;
        const bool insideGallery =
            pages->currentIndex() == 2 && !galleryFolder.empty();
        for (QAction *a : {newNoteAct, newFolderAct, newTopAct})
            a->setEnabled(!editing);
        for (QAction *a : {expandAct, collapseAct}) a->setEnabled(listing);
        viewActs->setEnabled(!editing);
        std::string f, n;
        const bool movable = !editing && selectedEntry(f, n) &&
                             (!n.empty() || !isBuiltIn(f));
        for (QAction *a : {renameAct, moveAct, trashAct}) a->setEnabled(movable);
        for (QAction *a : {saveAct, pdfAct, printAct, historyAct, undoAct,
                           redoAct, findAct})
            a->setEnabled(editing);
        runAct->setEnabled(editing && !runCommand("x").isEmpty());
        for (QAction *a : richActs) a->setEnabled(editing && richNote);
        convertAct->setEnabled(editing && !richNote);
        for (QAction *a : richBar) a->setVisible(editing && richNote);
        backAct->setEnabled(editing || insideGallery);
        forwardAct->setEnabled(!forwardStack.empty());
        homeAct->setEnabled(editing || insideGallery);
    }

    static std::string parentOf(const std::string &path) {
        const auto slash = path.rfind('/');
        return slash == std::string::npos ? "" : path.substr(0, slash);
    }

    void goBack() {
        if (pages->currentIndex() == 1) {
            if (!mayLeaveNote()) return;
            forwardStack.push_back({folder, note});
            showLibrary(folder);
        } else if (!galleryFolder.empty()) {
            const std::string left = galleryFolder;
            forwardStack.push_back({left, ""});
            galleryFolder = parentOf(left);
            showLibrary(left);
        }
    }

    void goForward() {
        if (forwardStack.empty()) return;
        const Place next = forwardStack.back();
        forwardStack.pop_back();
        if (next.note.empty()) {
            galleryFolder = next.folder;
            showLibrary();
        } else {
            folder = next.folder;
            openNote(next.note);
        }
    }

    void goHome() {
        if (pages->currentIndex() == 1 && !mayLeaveNote()) return;
        forwardStack.clear();
        galleryFolder.clear();
        showLibrary();
    }

    // Templates are ordinary notes in the Templates folder, so they can be
    // edited in the app. They are only created if the folder is missing.
    void seedTemplates() {
        guard([&] {
            for (const std::string &f : store.folders())
                if (str(f).compare(kTemplates, Qt::CaseInsensitive) == 0) return;
            const std::pair<const char *, const char *> defaults[] = {
                {"Meeting Notes",
                 "Meeting:\nDate: {date}\nAttendees:\n\nAgenda\n- \n\n"
                 "Decisions\n- \n\nAction Items\n- [ ] \n"},
                {"To-Do List",
                 "To-Do ({date})\n\n- [ ] \n- [ ] \n- [ ] \n"},
                {"Daily Journal",
                 "{date}\n\nWhat I did today:\n\nWhat went well:\n\n"
                 "Plan for tomorrow:\n"},
                {"Bug Report",
                 "Title:\nDate: {date}\n\nSteps to reproduce\n1. \n\n"
                 "Expected result:\n\nActual result:\n\nEnvironment:\n"},
            };
            for (const auto &t : defaults)
                store.save(kTemplates, t.first, t.second, "NoteMaker");
        });
    }

    void fillTemplateMenu() {
        templateMenu->clear();
        guard([&] {
            for (const std::string &name : store.notes(kTemplates)) {
                connect(templateMenu->addAction(str(name)), &QAction::triggered,
                        this, [this, name] { newFromTemplate(name); });
            }
        });
    }

    void newFromTemplate(const std::string &name) {
        std::string text;
        bool loaded = false;
        guard([&] {
            const QString today = QDate::currentDate().toString("yyyy-MM-dd");
            text = QString::fromStdString(store.load(kTemplates, name))
                       .replace("{date}", today).toStdString();
            loaded = true;
        });
        if (!loaded) return;
        const std::string target = selectedFolder();
        createNote(target.empty() || target == kTemplates
                       ? std::string(NoteStore::kMisc) : target,
                   text);
    }

    // Copies the open plain note into a new .note. The original is kept.
    void convertToRich() {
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
            dropDraft();
            forwardStack.clear();
            openNote(target);
        });
    }

    // The font changes how notes look; the files stay plain text.
    // Title, Subtitle and Body apply to whole paragraphs.
    void applyStyle(int size, int weight) {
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
    void toggleList(QTextListFormat::Style style) {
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

    void toggle(bool on, void (QTextCharFormat::*set)(bool)) {
        QTextCharFormat format;
        (format.*set)(on);
        rich->mergeCurrentCharFormat(format);
    }

    template <class F>
    QAction *richItem(QMenu *menu, const QString &text,
                      const QKeySequence &key, F run) {
        QAction *action = addItem(menu, text, key, run);
        richActs << action;
        return action;
    }

    void buildRichMenus(QMenu *format) {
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
    void buildFormatBar() {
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

    void applyFont(const QFont &font) {
        editor->setFont(font);
        QSettings("NoteMaker", "NoteMaker").setValue("font", font.toString());
    }

    void loadFont() {
        QFont font;
        const QString saved =
            QSettings("NoteMaker", "NoteMaker").value("font").toString();
        if (!saved.isEmpty() && font.fromString(saved)) editor->setFont(font);
    }

    // In a rich note, font changes affect only the selected text.
    void chooseFont() {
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

    void defaultFont() {
        if (pages->currentIndex() == 1 && richNote) {
            QTextCharFormat plain;
            plain.setFontPointSize(RichEditor::kBody);
            rich->setCurrentCharFormat(plain);
        } else {
            applyFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        }
    }

    void resizeFont(int step) {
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

    void setGalleryMode(bool on) {
        const std::string selected = selectedFolder();
        galleryMode = on;
        forwardStack.clear();
        if (on) galleryFolder = selected;  // open the folder picked in the list
        QSettings("NoteMaker", "NoteMaker").setValue("gallery", on);
        showLibrary(selected);
    }

    static bool isBuiltIn(const std::string &path) {
        return path == NoteStore::kMisc || path == kTemplates;
    }

    // The selected item. An empty note means a folder is selected.
    bool selectedEntry(std::string &inFolder, std::string &noteName) const {
        QString path, name;
        if (pages->currentIndex() == 2) {
            const auto picked = gallery->selectedItems();
            if (picked.isEmpty()) return false;
            path = picked[0]->data(Qt::UserRole).toString();
            name = picked[0]->data(Qt::UserRole + 1).toString();
        } else {
            const auto picked = tree->selectedItems();
            if (picked.isEmpty()) return false;
            path = picked[0]->data(0, Qt::UserRole).toString();
            name = picked[0]->data(0, Qt::UserRole + 1).toString();
        }
        inFolder = path.toStdString();
        noteName = name.toStdString();
        return true;
    }

    void refreshAfterChange(const std::string &select) {
        forwardStack.clear();  // old paths may no longer exist
        showLibrary(select);
    }

    void renameSelected() {
        std::string f, n;
        if (!selectedEntry(f, n)) return;
        QString current = str(n.empty() ? f.substr(f.rfind('/') + 1) : n);
        // The extension stays, so only the name is edited.
        if (!n.empty() && NoteStore::hasFormat(n))
            current.truncate(current.lastIndexOf('.'));
        bool ok = false;
        const QString name = QInputDialog::getText(
            this, "Rename", "New name:", QLineEdit::Normal, current, &ok).trimmed();
        if (!ok || name.isEmpty() || name == current) return;
        guard([&] {
            if (name.contains('/'))
                throw std::runtime_error("A name cannot contain /");
            std::string select = f;
            if (n.empty()) {
                store.renameFolder(f, name.toStdString());
                const std::string parent = parentOf(f);
                select = (parent.empty() ? "" : parent + "/") + name.toStdString();
            } else {
                store.renameNote(f, n, name.toStdString());
            }
            refreshAfterChange(select);
        });
    }

    void listFolders(const std::string &parent, QStringList &out) const {
        for (const std::string &sub : store.folders(parent)) {
            const std::string path = parent.empty() ? sub : parent + "/" + sub;
            out << str(path);
            listFolders(path, out);
        }
    }

    void moveSelected() {
        std::string f, n;
        if (!selectedEntry(f, n)) return;
        guard([&] {
            QStringList all, choices;
            listFolders("", all);
            const QString top = "(Top level)";
            if (n.empty() && !parentOf(f).empty()) choices << top;
            for (const QString &path : all) {
                if (n.empty()) {
                    // Not itself, its subfolders, its parent or Miscellaneous.
                    if (path == str(f) || path.startsWith(str(f) + "/") ||
                        path == str(parentOf(f)) || path == NoteStore::kMisc)
                        continue;
                } else if (path == str(f)) {
                    continue;
                }
                choices << path;
            }
            if (choices.isEmpty())
                throw std::runtime_error("There is no other folder to move to.");
            bool ok = false;
            const QString picked = QInputDialog::getItem(
                this, "Move To", "Folder:", choices, 0, false, &ok);
            if (!ok) return;
            const std::string target =
                picked == top ? std::string() : picked.toStdString();
            if (n.empty()) store.moveFolder(f, target);
            else store.moveNote(f, n, target);
            collapsed.remove(str(target));
            refreshAfterChange(n.empty() ? f : target);
        });
    }

    void trash(const std::filesystem::path &path) {
        if (!QFile::moveToTrash(QString::fromStdString(path.u8string())))
            throw std::runtime_error("Could not move to Trash: " +
                                     path.filename().u8string());
    }

    void trashSelected() {
        std::string f, n;
        if (!selectedEntry(f, n)) return;
        const QString what = n.empty()
            ? "the folder \"" + str(f) + "\" and everything in it"
            : "the note \"" + str(n) + "\"";
        if (QMessageBox::question(this, "Move to Trash",
                                  "Move " + what + " to the Trash?",
                                  QMessageBox::Yes | QMessageBox::Cancel,
                                  QMessageBox::Cancel) != QMessageBox::Yes)
            return;
        guard([&] {
            if (n.empty()) {
                trash(store.pathOf(f));
            } else {
                std::filesystem::path log = store.pathOf(f, n);
                trash(log);
                log += ".history";
                if (std::filesystem::exists(log)) trash(log);
                const auto copies = store.versionsPath(f, n);
                if (std::filesystem::exists(copies)) trash(copies);
            }
        });
        // Redraw even after an error, to show what is really on disk.
        std::string back = n.empty() ? parentOf(f) : f;
        refreshAfterChange(back);
    }

    struct Searchable {
        std::string folder, note;
        QString text;  // plain text, without rich formatting
    };

    void collectNotes(const std::string &parent, QList<Searchable> &out) const {
        for (const std::string &sub : store.folders(parent)) {
            const std::string path = parent.empty() ? sub : parent + "/" + sub;
            for (const std::string &n : store.notes(path)) {
                QString text = QString::fromStdString(store.load(path, n));
                if (isRich(str(n)) && isHtml(text)) {
                    QTextDocument converter;
                    converter.setHtml(text);
                    text = converter.toPlainText();
                }
                out.append({path, n, text});
            }
            collectNotes(path, out);
        }
    }

    // Finds notes by name or content, ignoring case.
    void searchLibrary() {
        QList<Searchable> all;
        guard([&] { collectNotes("", all); });

        QDialog dialog(this);
        dialog.setWindowTitle("Search Library");
        dialog.resize(560, 420);
        auto *layout = new QVBoxLayout(&dialog);
        auto *query = new QLineEdit;
        query->setPlaceholderText("Search note names and text");
        auto *count = new QLabel;
        count->setObjectName("status");
        auto *results = new QListWidget;
        layout->addWidget(query);
        layout->addWidget(results);
        layout->addWidget(count);

        connect(query, &QLineEdit::textChanged, &dialog, [&](const QString &term) {
            results->clear();
            count->clear();
            if (term.trimmed().isEmpty()) return;
            for (int i = 0; i < all.size(); ++i) {
                const Searchable &entry = all[i];
                const auto at = entry.text.indexOf(term, 0, Qt::CaseInsensitive);
                if (at < 0 && !str(entry.note).contains(term, Qt::CaseInsensitive))
                    continue;
                QString detail = "Name matches";
                if (at >= 0) {
                    // Show the matching line, trimmed around the match.
                    const auto start =
                        at == 0 ? 0 : entry.text.lastIndexOf('\n', at - 1) + 1;
                    auto end = entry.text.indexOf('\n', at);
                    if (end < 0) end = entry.text.size();
                    const auto from = qMax(start, at - 30);
                    detail = QString("Line %1:  %2")
                        .arg(entry.text.left(at).count('\n') + 1)
                        .arg(entry.text.mid(from, qMin<qsizetype>(end - from, 80))
                                 .trimmed());
                }
                auto *item = new QListWidgetItem(
                    str(entry.note) + "   —   " + str(entry.folder) + "\n" + detail,
                    results);
                item->setData(Qt::UserRole, i);
            }
            if (results->count()) results->setCurrentRow(0);
            count->setText(QString("%1 %2 found").arg(results->count())
                               .arg(results->count() == 1 ? "note" : "notes"));
        });

        int chosen = -1;
        auto choose = [&] {
            if (!results->currentItem()) return;
            chosen = results->currentItem()->data(Qt::UserRole).toInt();
            dialog.accept();
        };
        connect(query, &QLineEdit::returnPressed, &dialog, choose);
        connect(results, &QListWidget::itemDoubleClicked, &dialog, choose);

        dialog.exec();
        if (chosen < 0) return;
        if (pages->currentIndex() == 1 && !mayLeaveNote()) return;
        const QString term = query->text();
        const Searchable &found = all[chosen];
        folder = found.folder;
        forwardStack.clear();
        openNote(found.note);
        // Highlight the match in the opened note.
        if (pages->currentIndex() == 1 &&
            found.text.contains(term, Qt::CaseInsensitive)) {
            findBar->show();
            findBox->setText(term);
            find();
        }
    }

    void toggleTerminal() {
        showTerminal(terminal->isHidden());
    }

    void showTerminal(bool show) {
        terminal->setVisible(show);
        terminalAct->setText(show ? "Hide Terminal" : "Show Terminal");
        terminalAct->setIconText("Terminal");
        if (show) terminal->focusInput();
    }

    // Wraps a path in quotes so the shell reads it as one word.
    static QString quoted(QString path) {
        return "'" + path.replace("'", "'\\''") + "'";
    }

    // The command for the open note, or empty if it cannot be run.
    QString runCommand(const QString &path) const {
        const QString name = str(note).toLower();
        const QString file = quoted(path);
        if (name.endsWith(".py")) return "python3 -u " + file;
        if (name.endsWith(".js")) return "node " + file;
        if (name.endsWith(".java")) return "java " + file;
        if (name.endsWith(".sh")) return "sh " + file;
        if (name.endsWith(".cpp")) {
            const QString program = quoted(QDir::tempPath() + "/notemaker-run");
            return "c++ -std=c++17 " + file + " -o " + program + " && " + program;
        }
        return {};
    }

    // Saves first, because the program reads the file on disk.
    void runFile() {
        if (doc()->isModified() && !save()) return;
        showTerminal(true);
        if (terminal->isRunning()) {
            terminal->run("");  // explains that something is still running
            return;
        }
        guard([&] {
            terminal->setDirectory(
                QString::fromStdString(store.pathOf(folder).u8string()));
            terminal->run(runCommand(
                QString::fromStdString(store.pathOf(folder, note).u8string())));
        });
    }

    // A copy of what is on screen, including unsaved changes.
    std::unique_ptr<QTextDocument> printableCopy() const {
        if (richNote)
            return std::unique_ptr<QTextDocument>(rich->document()->clone());
        auto copy = std::make_unique<QTextDocument>();
        QFont font = editor->font();
        if (font.pointSize() > 12) font.setPointSize(12);
        copy->setDefaultFont(font);
        copy->setPlainText(editor->toPlainText());
        return copy;
    }

public:
    // Returns false if the file could not be written.
    bool exportPdf(const QString &path) {
        QSaveFile file(path);  // keeps any old PDF if writing fails
        if (!file.open(QIODevice::WriteOnly)) return false;
        {
            QPdfWriter writer(&file);
            writer.setPageSize(QPageSize(QPageSize::A4));
            writer.setTitle(str(note));
            printableCopy()->print(&writer);
        }  // the PDF is completed when the writer closes
        return file.commit();
    }

private:
    void choosePdf() {
        QString name = str(note);
        if (NoteStore::hasFormat(note)) name.truncate(name.lastIndexOf('.'));

        // Qt's own save window, in place of the macOS one.
        QFileDialog dialog(this, "Export as PDF");
        dialog.setOption(QFileDialog::DontUseNativeDialog);
        dialog.setAcceptMode(QFileDialog::AcceptSave);
        dialog.setNameFilter("PDF (*.pdf)");
        dialog.setDefaultSuffix("pdf");
        dialog.setDirectory(QStandardPaths::writableLocation(
            QStandardPaths::DesktopLocation));
        dialog.selectFile(name + ".pdf");
        if (dialog.exec() != QDialog::Accepted) return;
        const QString path = dialog.selectedFiles().value(0);
        if (path.isEmpty()) return;

        if (!exportPdf(path)) {
            QMessageBox::warning(this, "Export failed", "Could not write " + path);
            return;
        }
        status->setText("Exported to " + path);
        QMessageBox box(QMessageBox::Information, "PDF exported",
                        "Saved to:\n" + path, QMessageBox::Ok, this);
        box.setTextFormat(Qt::PlainText);
        QPushButton *reveal =
            box.addButton("Show in Finder", QMessageBox::ActionRole);
        box.exec();
        if (box.clickedButton() == reveal)
            QProcess::startDetached("open", {"-R", path});
    }

    void printNote() {
        QPrinter printer(QPrinter::HighResolution);
        printer.setDocName(str(note));
        QPrintDialog dialog(&printer, this);
        if (dialog.exec() == QDialog::Accepted) printableCopy()->print(&printer);
    }

    // Right-click menu for the list and gallery.
    void showItemMenu(const QPoint &where) {
        updateActions();
        QMenu menu(this);
        menu.addActions({newNoteAct, newFolderAct});
        menu.addSeparator();
        menu.addActions({renameAct, moveAct, trashAct});
        menu.exec(where);
    }

    // The selected folder, or the folder holding the selected note.
    std::string selectedFolder() const {
        if (pages->currentIndex() == 2) {
            // A selected folder, otherwise the folder being shown.
            const auto picked = gallery->selectedItems();
            if (picked.isEmpty() ||
                !picked[0]->data(Qt::UserRole + 1).toString().isEmpty())
                return galleryFolder;
            return picked[0]->data(Qt::UserRole).toString().toStdString();
        }
        const auto selected = tree->selectedItems();
        if (selected.isEmpty()) return {};
        return selected[0]->data(0, Qt::UserRole).toString().toStdString();
    }

    void createFolder(std::string parent) {
        // Miscellaneous only holds loose notes.
        if (parent == NoteStore::kMisc) parent.clear();
        const QString name = askName(
            parent.empty() ? QString("New Folder")
                           : "New Folder in " + str(parent));
        if (name.isEmpty()) return;
        guard([&] {
            if (name.contains('/'))
                throw std::runtime_error("A folder name cannot contain /");
            const std::string path = parent.empty()
                ? name.toStdString() : parent + "/" + name.toStdString();
            store.createFolder(path);
            collapsed.remove(str(parent));
            galleryFolder = parent;
            showLibrary(path);
        });
    }

    void buildLibrary() {
        tree = new QTreeWidget;
        tree->setHeaderLabels({"Name", "Last change"});
        tree->header()->setSectionResizeMode(0, QHeaderView::Stretch);
        tree->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
        tree->header()->setStretchLastSection(false);
        tree->setIconSize(QSize(20, 20));
        tree->setIndentation(22);
        tree->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(tree, &QTreeWidget::customContextMenuRequested, this,
                [this](const QPoint &pos) {
                    if (QTreeWidgetItem *item = tree->itemAt(pos))
                        tree->setCurrentItem(item);
                    else
                        tree->clearSelection();
                    showItemMenu(tree->viewport()->mapToGlobal(pos));
                });
        connect(tree, &QTreeWidget::itemSelectionChanged, this,
                [this] { updateActions(); });
        auto *page = new QWidget;
        auto *layout = new QVBoxLayout(page);
        layout->setContentsMargins(0, 0, 0, 0);
        auto *heading = new QLabel("My Library");
        heading->setObjectName("heading");
        layout->addWidget(heading);
        layout->addWidget(tree);
        pages->addWidget(page);

        connect(tree, &QTreeWidget::itemCollapsed, this,
                [this](QTreeWidgetItem *item) {
                    collapsed.insert(item->data(0, Qt::UserRole).toString());
                });
        connect(tree, &QTreeWidget::itemExpanded, this,
                [this](QTreeWidgetItem *item) {
                    collapsed.remove(item->data(0, Qt::UserRole).toString());
                });
        connect(tree, &QTreeWidget::itemDoubleClicked, this,
                [this](QTreeWidgetItem *item, int) {
                    const QString name = item->data(0, Qt::UserRole + 1).toString();
                    if (name.isEmpty()) return;  // folders just open and close
                    folder = item->data(0, Qt::UserRole).toString().toStdString();
                    forwardStack.clear();
                    openNote(name.toStdString());
                });
    }

    void buildEditor() {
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

    void buildGallery() {
        auto *page = new QWidget;
        auto *layout = new QVBoxLayout(page);
        galleryTitle = new QLabel;
        galleryTitle->setTextFormat(Qt::PlainText);
        galleryTitle->setObjectName("heading");
        layout->setContentsMargins(0, 0, 0, 0);
        gallery = new QListWidget;
        gallery->setViewMode(QListView::IconMode);
        gallery->setIconSize(QSize(64, 64));
        gallery->setGridSize(QSize(140, 130));
        gallery->setResizeMode(QListView::Adjust);
        gallery->setMovement(QListView::Static);
        gallery->setWordWrap(true);
        gallery->setContextMenuPolicy(Qt::CustomContextMenu);
        connect(gallery, &QListWidget::customContextMenuRequested, this,
                [this](const QPoint &pos) {
                    if (QListWidgetItem *item = gallery->itemAt(pos))
                        gallery->setCurrentItem(item);
                    else
                        gallery->clearSelection();
                    showItemMenu(gallery->viewport()->mapToGlobal(pos));
                });
        connect(gallery, &QListWidget::itemSelectionChanged, this,
                [this] { updateActions(); });
        layout->addWidget(galleryTitle);
        layout->addWidget(gallery);
        pages->addWidget(page);

        // Queued, because opening a folder replaces the item just clicked.
        connect(gallery, &QListWidget::itemDoubleClicked, this,
                [this](QListWidgetItem *item) {
                    const std::string path =
                        item->data(Qt::UserRole).toString().toStdString();
                    const QString name = item->data(Qt::UserRole + 1).toString();
                    forwardStack.clear();
                    if (name.isEmpty()) {
                        galleryFolder = path;
                        showLibrary();
                    } else {
                        folder = path;
                        openNote(name.toStdString());
                    }
                }, Qt::QueuedConnection);
    }

    void addTile(bool isFolder, const QString &label,
                 const std::string &path, const std::string &noteName) {
        auto *item = new QListWidgetItem(drawIcon(isFolder), label, gallery);
        item->setData(Qt::UserRole, str(path));
        item->setData(Qt::UserRole + 1, str(noteName));
        item->setToolTip(label);
    }

    void fillGallery(const std::string &select) {
        gallery->clear();
        galleryTitle->setText(galleryFolder.empty()
            ? QString("Library")
            : "Library / " + str(galleryFolder).replace("/", " / "));
        for (const std::string &sub : store.folders(galleryFolder)) {
            const std::string path =
                galleryFolder.empty() ? sub : galleryFolder + "/" + sub;
            addTile(true, str(sub), path, "");
            if (path == select)
                gallery->item(gallery->count() - 1)->setSelected(true);
        }
        if (galleryFolder.empty()) return;  // the top level holds only folders
        for (const std::string &n : store.notes(galleryFolder))
            addTile(false, str(n), galleryFolder, n);
    }

    // Rebuilds the current view and selects the given folder.
    void showLibrary(const std::string &select = "") {
        pages->setCurrentIndex(galleryMode ? 2 : 0);
        const QSet<QString> closed = collapsed;
        guard([&] {
            if (galleryMode) {
                fillGallery(select);
                return;
            }
            tree->clear();
            for (const std::string &f : store.folders())
                addFolder(tree->invisibleRootItem(), f, str(f), closed, str(select));
        });
        updateActions();
    }

    void addFolder(QTreeWidgetItem *parent, const std::string &path,
                   const QString &name, const QSet<QString> &closed,
                   const QString &select) {
        auto *item = new QTreeWidgetItem(parent, {name});
        item->setIcon(0, drawIcon(true));
        item->setData(0, Qt::UserRole, str(path));
        for (const std::string &sub : store.folders(path))
            addFolder(item, path + "/" + sub, str(sub), closed, select);
        for (const std::string &n : store.notes(path)) {
            QString change;
            const auto log = store.history(path, n);
            if (!log.empty()) {
                const HistoryEntry &last = log.back();
                change = QString("%1 by %2, %3 %4")
                             .arg(str(last.action), str(last.editor),
                                  str(last.date), str(last.time));
            }
            auto *file = new QTreeWidgetItem(item, {str(n), change});
            file->setIcon(0, drawIcon(false));
            file->setData(0, Qt::UserRole, str(path));
            file->setData(0, Qt::UserRole + 1, str(n));
        }
        item->setExpanded(!closed.contains(str(path)));
        if (str(path) == select) item->setSelected(true);
    }

    // Asks who is saving. Returns an empty string if cancelled.
    // The last author used is filled in, so Enter accepts it.
    std::string askAuthor() {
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

    static bool isRich(const QString &name) {
        return name.endsWith(".note", Qt::CaseInsensitive);
    }
    static bool isHtml(const QString &text) {
        return text.startsWith("<!DOCTYPE HTML", Qt::CaseInsensitive);
    }

    void createNote(const std::string &target, const std::string &text = "") {
        QString name = askName("New Note");
        if (name.isEmpty()) return;
        // Skip the format question if the name already ends in one.
        if (!NoteStore::hasFormat(name.toStdString())) {
            QStringList choices;
            for (const std::string &f : NoteStore::formats()) choices << str(f);
            bool ok = false;
            const int preferred = choices.indexOf(".note");
            const QString format = QInputDialog::getItem(
                this, "New Note", "Format:", choices, preferred, false, &ok);
            if (!ok) return;
            if (format != ".txt") name += format;
        }
        guard([&] {
            // Never overwrite an existing note with an empty one.
            bool taken = store.exists(target, name.toStdString());
            for (const std::string &n : store.notes(target)) {
                if (str(n).compare(name, Qt::CaseInsensitive) == 0) taken = true;
            }
            if (taken) throw std::runtime_error("That note already exists.");
            const std::string author = askAuthor();
            if (author.empty()) return;
            // A formatted template saved as plain text loses its formatting.
            QString content = QString::fromStdString(text);
            if (isHtml(content) && !isRich(name)) {
                QTextDocument converter;
                converter.setHtml(content);
                content = converter.toPlainText();
            }
            store.save(target, name.toStdString(), content.toStdString(), author);
            folder = target;
            forwardStack.clear();
            openNote(name.toStdString());
        });
    }

    void openNote(const std::string &name) {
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

    void updateTitle() {
        noteTitle->setText(str(folder) + " / " + str(note) +
                           (doc()->isModified() ? "  •  Unsaved" : ""));
    }

    void updateStatus() {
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

    void dropDraft() {
        QFile::remove(draftPath);
        draftWritten = false;
    }

    bool save() {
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
    bool mayLeaveNote() {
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

    // Every save ever logged for this note, newest first.
    void showHistory() {
        guard([&] {
            const auto log = store.history(folder, note);
            QDialog dialog(this);
            dialog.setWindowTitle(
                QString("Save History (%1 %2)").arg(log.size())
                    .arg(log.size() == 1 ? "entry" : "entries"));
            dialog.resize(550, 350);

            auto *table = new QTableWidget(static_cast<int>(log.size()), 4);
            table->setHorizontalHeaderLabels({"Date", "Time", "Author", "Action"});
            table->setEditTriggers(QAbstractItemView::NoEditTriggers);
            table->horizontalHeader()->setStretchLastSection(true);
            int row = 0;
            for (auto e = log.rbegin(); e != log.rend(); ++e, ++row) {
                table->setItem(row, 0, new QTableWidgetItem(str(e->date)));
                table->setItem(row, 1, new QTableWidgetItem(str(e->time)));
                table->setItem(row, 2, new QTableWidgetItem(str(e->editor)));
                table->setItem(row, 3, new QTableWidgetItem(str(e->action)));
            }
            table->setSelectionBehavior(QAbstractItemView::SelectRows);
            table->setSelectionMode(QAbstractItemView::SingleSelection);

            auto *layout = new QVBoxLayout(&dialog);
            layout->addWidget(table);
            auto *buttons = new QHBoxLayout;
            auto *hint = new QLabel("Select a save to view or restore it.");
            hint->setObjectName("status");
            buttons->addWidget(hint);
            buttons->addStretch();
            auto *view = button("View", buttons);
            auto *restore = button("Restore", buttons);
            layout->addLayout(buttons);

            // Rows run newest first; version numbers run oldest first.
            auto version = [&] {
                return log.size() - 1 - static_cast<std::size_t>(table->currentRow());
            };
            auto update = [&] {
                const bool chosen = table->currentRow() >= 0;
                const bool kept =
                    chosen && store.hasVersion(folder, note, version());
                view->setEnabled(kept);
                restore->setEnabled(kept);
                if (chosen && !kept)
                    hint->setText("No copy was kept for this older save.");
                else
                    hint->setText("Select a save to view or restore it.");
            };
            connect(table, &QTableWidget::currentCellChanged, &dialog,
                    [&](int, int, int, int) { update(); });
            update();

            std::size_t wanted = 0;
            bool restoring = false;
            auto choose = [&] {
                wanted = version();
                restoring = true;
                dialog.accept();
            };
            connect(restore, &QPushButton::clicked, &dialog, choose);
            connect(view, &QPushButton::clicked, &dialog, [&] {
                guard([&] { showVersion(version(), log[version()], &dialog); });
            });

            dialog.exec();
            if (restoring) restoreVersion(wanted);
        });
    }

    // Shows an old version without changing anything.
    void showVersion(std::size_t index, const HistoryEntry &entry,
                     QWidget *parent) {
        const QString content =
            QString::fromStdString(store.loadVersion(folder, note, index));
        QDialog dialog(parent);
        dialog.setWindowTitle("Version of " + str(entry.date) + " " +
                              str(entry.time) + " by " + str(entry.editor));
        dialog.resize(600, 420);
        auto *text = new QTextEdit;
        text->setReadOnly(true);
        if (richNote && isHtml(content)) {
            text->setHtml(content);
        } else {
            text->setFont(editor->font());
            text->setPlainText(content);
        }
        (new QVBoxLayout(&dialog))->addWidget(text);
        dialog.exec();
    }

    // Puts an old version in the editor. Nothing is written until Save.
    void restoreVersion(std::size_t index) {
        if (doc()->isModified() &&
            QMessageBox::question(
                this, "Restore version",
                "Replace your unsaved changes with the older version?",
                QMessageBox::Yes | QMessageBox::Cancel,
                QMessageBox::Cancel) != QMessageBox::Yes)
            return;
        const QString content =
            QString::fromStdString(store.loadVersion(folder, note, index));
        if (richNote && isHtml(content)) rich->setHtml(content);
        else if (richNote) rich->setPlainText(content);
        else editor->setPlainText(content);
        doc()->setModified(true);
        updateTitle();
        updateStatus();
        status->setText("Older version restored. Press Cmd+S to keep it.");
    }

    // Case-insensitive, wraps around to the top.
    bool find() {
        const QString term = findBox->text();
        if (term.isEmpty()) return false;
        return withEditor([&](auto *e) {
            if (e->find(term)) return true;
            e->moveCursor(QTextCursor::Start);
            return e->find(term);
        });
    }

    void replaceOne() {
        QTextCursor cursor = withEditor([](auto *e) { return e->textCursor(); });
        if (cursor.hasSelection() &&
            cursor.selectedText().compare(findBox->text(),
                                          Qt::CaseInsensitive) == 0) {
            cursor.insertText(replaceBox->text());
        }
        find();
    }

    // One Undo reverts the whole Replace All.
    void replaceEvery() {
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
};

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    applyTheme(app, app.palette().color(QPalette::Window).lightness() < 128);
    MainWindow window(
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) +
        "/NoteMakerLibrary");
    window.show();
    window.offerRecovery();
    return app.exec();
}
