#include "MainWindow.h"

MainWindow::MainWindow(const QString &root)
    : store(root.toStdString()) {
    setWindowTitle("NoteMaker");
    resize(960, 640);
    restoreGeometry(
        QSettings("NoteMaker", "NoteMaker").value("geometry").toByteArray());
    pages = new QStackedWidget;
    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0);   // panes touch, like VS Code
    layout->setSpacing(0);
    navBar = new QToolBar;
    layout->addWidget(navBar);
    tabBar = new QTabBar;
    tabBar->setTabsClosable(false);  // each tab gets its own button
    tabBar->setExpanding(false);
    tabBar->setDrawBase(false);
    tabBar->setElideMode(Qt::ElideRight);
    tabBar->hide();
    buildSidebar();
    connect(tabBar, &QTabBar::currentChanged, this, [this](int i) {
        if (!switching && i >= 0 && i < static_cast<int>(tabs.size()))
            selectTab(i);
    });
    // Clicking a tab always returns to its note, even from the library.
    connect(tabBar, &QTabBar::tabBarClicked, this, [this](int i) {
        if (i < 0 || i >= static_cast<int>(tabs.size())) return;
        selectTab(i);
        pages->setCurrentIndex(1);
    });
    connect(tabBar, &QTabBar::tabCloseRequested, this,
            [this](int i) { closeTabAt(i); });
    terminal = new TerminalPanel;
    terminal->setDirectory(root);
    terminal->hide();
    auto *splitter = new QSplitter(Qt::Vertical);
    splitter->addWidget(pages);
    splitter->addWidget(terminal);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    splitter->setChildrenCollapsible(false);
    splitter->setHandleWidth(3);
    auto *right = new QWidget;
    auto *rightLayout = new QVBoxLayout(right);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);
    rightLayout->addWidget(tabBar);
    rightLayout->addWidget(splitter, 1);
    auto *sideSplit = new QSplitter(Qt::Horizontal);
    sideSplit->addWidget(sidebarBox);
    sideSplit->addWidget(right);
    sideSplit->setStretchFactor(0, 0);
    sideSplit->setStretchFactor(1, 1);
    sideSplit->setSizes({240, 720});
    sideSplit->setChildrenCollapsible(false);
    sideSplit->setHandleWidth(3);
    layout->addWidget(sideSplit, 1);
    buildLibrary();
    buildEditor();
    buildGallery();
    galleryMode = QSettings("NoteMaker", "NoteMaker").value("gallery").toBool();
    seedTemplates();
    buildMenuBar(layout);
    buildFormatBar();
    navBar->insertAction(richBar.first(), sidebarAct);  // before the rich-text buttons
    // A Run button for code files, shown only when the open file can be run.
    runBarAct = new QAction("\u25B6 Run", this);
    connect(runBarAct, &QAction::triggered, this, [this] { runFile(); });
    navBar->insertAction(sidebarAct, runBarAct);
    if (QWidget *w = navBar->widgetForAction(runBarAct)) w->setObjectName("runButton");
    sidebarAct->setText(sidebarWanted ? "Hide Sidebar" : "Show Sidebar");
    connect(pages, &QStackedWidget::currentChanged, this, [this] { applySidebar(); });
    applySidebar();
    connect(qApp, &QApplication::focusChanged, this,
            [this](QWidget *, QWidget *) { updateActions(); });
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

// Stops focus changes from reaching a window that is being torn down.
MainWindow::~MainWindow() {
    disconnect(qApp, nullptr, this, nullptr);
}

void MainWindow::closeEvent(QCloseEvent *event) {
    // Ask about each tab that has unsaved changes.
    for (int i = 0; i < static_cast<int>(tabs.size()); ++i) {
        if (!isDirty(tabs[i])) continue;
        selectTab(i);
        pages->setCurrentIndex(1);
        if (!mayLeaveNote()) {
            event->ignore();
            return;
        }
    }
    event->accept();
    QSettings("NoteMaker", "NoteMaker").setValue("geometry", saveGeometry());
}

QString MainWindow::askName(const QString &heading) {
    bool ok = false;
    const QString name = QInputDialog::getText(
        this, heading, "Name:", QLineEdit::Normal, "", &ok).trimmed();
    return ok ? name : QString();
}

// Greys out whatever does not apply to the current screen.
void MainWindow::updateActions() {
    const bool editing = pages->currentIndex() == 1;
    const bool listing = pages->currentIndex() == 0;
    const bool insideGallery =
        pages->currentIndex() == 2 && !galleryFolder.empty();
    // New and rename work from the sidebar while editing, too.
    for (QAction *a : {newNoteAct, newFolderAct, newTopAct}) a->setEnabled(true);
    for (QAction *a : {expandAct, collapseAct}) a->setEnabled(listing);
    viewActs->setEnabled(!editing);
    std::string f, n;
    const bool movable = selectedEntry(f, n) &&
                         (!n.empty() || !isBuiltIn(f));
    for (QAction *a : {renameAct, moveAct, trashAct}) a->setEnabled(movable);
    closeTabAct->setEnabled(editing);
    for (QAction *a : {nextTabAct, prevTabAct}) a->setEnabled(tabs.size() > 1);
    for (QAction *a : {saveAct, pdfAct, printAct, historyAct, undoAct,
                       redoAct, findAct})
        a->setEnabled(editing);
    commitAct->setEnabled(editing);
    commitsAct->setEnabled(editing);
    initVcAct->setEnabled(editing || (selectedEntry(f, n) && n.empty()));
    runAct->setEnabled(editing && !runCommand("x").isEmpty());
    if (runBarAct) runBarAct->setVisible(runAct->isEnabled());
    for (QAction *a : richActs) a->setEnabled(editing && richNote);
    convertAct->setEnabled(editing && !richNote);
    for (QAction *a : richBar) a->setVisible(editing && richNote);
    backAct->setEnabled(editing || insideGallery);
    forwardAct->setEnabled(!forwardStack.empty());
    homeAct->setEnabled(editing || insideGallery);
}
