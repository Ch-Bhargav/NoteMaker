#pragma once

// The main window. Its functions are split by topic across several files:
//   MainWindow.cpp  
//   Menus.cpp       
//   Library.cpp     
//   FileActions.cpp 
//   EditorPage.cpp  
//   Versioning.cpp  version control: turn on, commit, revert
//   History.cpp     
//   Formatting.cpp  
//   Tools.cpp       

#include "Common.h"
#include "Editors.h"
#include "NoteStore.h"
#include "TerminalPanel.h"
#include "Theme.h"

class MainWindow : public QWidget {
    struct Place {
        std::string folder, note;  // an empty note means a gallery folder
    };
    struct Searchable {
        std::string folder, note;
        QString text;  // plain text, without rich formatting
    };

public:
    explicit MainWindow(const QString &root);
    ~MainWindow() override;
    // The draft holds the folder, the note name, then the unsaved content.
    void writeDraft();
    // Called once at launch, in case the app closed with unsaved text.
    void offerRecovery();
    // Returns false if the file could not be written.
    bool exportPdf(const QString &path);

protected:
    void closeEvent(QCloseEvent *event) override;

private:
    NoteStore store;
    QString draftPath;
    bool draftWritten = false;
    std::string folder, note;  // what is currently open
    QString lastAuthor;
    QStackedWidget *pages;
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
    // One tab per open note. editor, rich, editors, folder, note and richNote
    // always describe the tab that is showing, so the rest of the code does
    // not need to know about tabs.
    struct Tab {
        std::string folder, note;
        bool isRich = false;
        QStackedWidget *editors = nullptr;
        QPlainTextEdit *codeEd = nullptr;
        RichEditor *richEd = nullptr;
    };
    std::vector<Tab> tabs;
    Tab placeholder;  // stands in while no note is open
    QTabBar *tabBar;
    // The explorer on the left: the whole library, always visible.
    QWidget *sidebarBox;
    bool sidebarWanted = true;  // the user's choice; shown only on the editor page
    QTreeWidget *sidebar;
    QSet<QString> sidebarOpen;  // folders the user has expanded
    QAction *sidebarAct;
    QStackedWidget *tabStack;
    bool switching = false;
    QAction *closeTabAct, *nextTabAct, *prevTabAct;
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
    QTextDocument *doc();
    QLineEdit *findBox, *replaceBox;
    QWidget *findBar;
    QAction *backAct, *newNoteAct, *newFolderAct, *newTopAct, *saveAct,
        *historyAct, *initVcAct, *commitAct, *commitsAct, *undoAct, *redoAct, *findAct, *expandAct, *collapseAct, *convertAct,
        *renameAct, *moveAct, *trashAct,
        *searchAct, *pdfAct, *printAct,
        *runAct, *terminalAct;
    QAction *runBarAct = nullptr;  // the Run button in the top bar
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
    QString askName(const QString &heading);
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
    void sendToFocus(const char *slot);
    // On macOS this appears in the bar at the top of the screen.
    void buildMenuBar(QVBoxLayout *layout);
    // Greys out whatever does not apply to the current screen.
    void updateActions();
    static std::string parentOf(const std::string &path);
    void goBack();
    void goForward();
    void goHome();
    // Templates are ordinary notes in the Templates folder, so they can be
    // edited in the app. They are only created if the folder is missing.
    void seedTemplates();
    void fillTemplateMenu();
    void newFromTemplate(const std::string &name);
    // Copies the open plain note into a new .note. The original is kept.
    void convertToRich();
    // The font changes how notes look; the files stay plain text.
    // Title, Subtitle and Body apply to whole paragraphs.
    void applyStyle(int size, int weight);
    // Choosing the same list type again turns the list off.
    void toggleList(QTextListFormat::Style style);
    void toggle(bool on, void (QTextCharFormat::*set)(bool));
    template <class F>
    QAction *richItem(QMenu *menu, const QString &text,
                      const QKeySequence &key, F run) {
        QAction *action = addItem(menu, text, key, run);
        richActs << action;
        return action;
    }
    void buildRichMenus(QMenu *format);
    // Formatting buttons beside navigation, shown only for rich notes.
    void buildFormatBar();
    void applyFont(const QFont &font);
    void loadFont();
    // In a rich note, font changes affect only the selected text.
    void chooseFont();
    void defaultFont();
    void resizeFont(int step);
    void setGalleryMode(bool on);
    static bool isBuiltIn(const std::string &path);
    // The selected item. An empty note means a folder is selected.
    bool selectedEntry(std::string &inFolder, std::string &noteName) const;
    void refreshAfterChange(const std::string &select);
    void renameSelected();
    void listFolders(const std::string &parent, QStringList &out) const;
    void moveSelected();
    void trash(const std::filesystem::path &path);
    void trashSelected();
    void collectNotes(const std::string &parent, QList<Searchable> &out) const;
    // Finds notes by name or content, ignoring case.
    void searchLibrary();
    void toggleTerminal();
    void showTerminal(bool show);
    // Wraps a path in quotes so the shell reads it as one word.
    static QString quoted(QString path);
    // The command for the open note, or empty if it cannot be run.
    QString runCommand(const QString &path) const;
    // Saves first, because the program reads the file on disk.
    void runFile();
    // A copy of what is on screen, including unsaved changes.
    std::unique_ptr<QTextDocument> printableCopy() const;
    void choosePdf();
    void printNote();
    // Right-click menu for the list and gallery.
    void showItemMenu(const QPoint &where);
    // The selected folder, or the folder holding the selected note.
    std::string selectedFolder() const;
    void createFolder(std::string parent);
    void buildLibrary();
    void buildEditor();
    void buildGallery();
    void addTile(bool isFolder, const QString &label,
                 const std::string &path, const std::string &noteName);
    void fillGallery(const std::string &select);
    // Rebuilds the current view and selects the given folder.
    void showLibrary(const std::string &select = "");
    void addFolder(QTreeWidgetItem *parent, const std::string &path,
                   const QString &name, const QSet<QString> &closed,
                   const QString &select);
    // Asks who is saving. Returns an empty string if cancelled.
    // The last author used is filled in, so Enter accepts it.
    std::string askAuthor();
    static bool isRich(const QString &name);
    static bool isHtml(const QString &text);
    void createNote(const std::string &target, const std::string &text = "");
    void openNote(const std::string &name);
    void buildSidebar();
    void refreshSidebar();
    void addSidebarFolder(QTreeWidgetItem *parent, const std::string &path,
                          const QString &name);
    void toggleSidebar();
    void applySidebar();
    bool sidebarActive() const;
    void libraryChanged(const std::string &select);
    void wireEditors(QPlainTextEdit *plain, QTextEdit *formatted);
    int addTab(const std::string &f, const std::string &n);
    void selectTab(int index);
    bool closeTabAt(int index);
    void moveTab(int step);
    bool isDirty(const Tab &t) const;
    bool noteIsOpen(const std::string &f, const std::string &n) const;
    QList<QPlainTextEdit *> codeEditors() const;
    void updateTitle();
    void updateStatus();
    void dropDraft();
    bool save();
    // Returns false if the user wants to stay on the note.
    bool mayLeaveNote();
    // Every save ever logged for this note, newest first.
    void showHistory();
    void initVersionControl();
    void commitNote();
    void showCommits();
    void revertToCommit(std::size_t index);
    // Shows an old version without changing anything.
    void showVersion(std::size_t index, const HistoryEntry &entry,
                     QWidget *parent);
    // Puts an old version in the editor. Nothing is written until Save.
    void restoreVersion(std::size_t index);
    // Case-insensitive, wraps around to the top.
    bool find();
    void replaceOne();
    // One Undo reverts the whole Replace All.
    void replaceEvery();
};
