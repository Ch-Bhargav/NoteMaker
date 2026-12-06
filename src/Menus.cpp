#include "MainWindow.h"

// Cut, copy and paste act on whichever text box has the cursor.
void MainWindow::sendToFocus(const char *slot) {
    if (QWidget *w = QApplication::focusWidget())
        QMetaObject::invokeMethod(w, slot);
}

// On macOS this appears in the bar at the top of the screen.
void MainWindow::buildMenuBar(QVBoxLayout *layout) {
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
    closeTabAct = addItem(file, "Close Tab", QKeySequence::Close,
                          [this] { closeTabAt(tabBar->currentIndex()); });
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

    QMenu *version = bar->addMenu("Version");
    initVcAct = addItem(version, "Turn On Version Control",
                        QKeySequence(), [this] { initVersionControl(); });
    version->addSeparator();
    commitAct = addItem(version, "Commit...", QKeySequence("Ctrl+K"),
                        [this] { commitNote(); });
    commitsAct = addItem(version, "Commits and Revert...",
                         QKeySequence("Ctrl+Shift+K"),
                         [this] { showCommits(); });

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
    sidebarAct = addItem(view, "Hide Sidebar", QKeySequence("Ctrl+B"),
                         [this] { toggleSidebar(); });
    sidebarAct->setIconText("Sidebar");
    view->addSeparator();
    nextTabAct = addItem(view, "Next Tab", QKeySequence("Ctrl+Alt+Right"),
                         [this] { moveTab(1); });
    prevTabAct = addItem(view, "Previous Tab", QKeySequence("Ctrl+Alt+Left"),
                         [this] { moveTab(-1); });
    view->addSeparator();
    expandAct = addItem(view, "Expand All Folders", QKeySequence(),
                        [this] { tree->expandAll(); });
    collapseAct = addItem(view, "Collapse All Folders", QKeySequence(),
                          [this] { tree->collapseAll(); });
}

void MainWindow::setGalleryMode(bool on) {
    const std::string selected = selectedFolder();
    galleryMode = on;
    forwardStack.clear();
    if (on) galleryFolder = selected;  // open the folder picked in the list
    QSettings("NoteMaker", "NoteMaker").setValue("gallery", on);
    showLibrary(selected);
}

// Right-click menu for the list and gallery.
void MainWindow::showItemMenu(const QPoint &where) {
    updateActions();
    QMenu menu(this);
    menu.addActions({newNoteAct, newFolderAct});
    menu.addSeparator();
    menu.addActions({renameAct, moveAct, trashAct});
    std::string f, n;
    if (selectedEntry(f, n) && n.empty()) {
        menu.addSeparator();
        menu.addAction(initVcAct);
    }
    menu.exec(where);
}
