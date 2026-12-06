#include "MainWindow.h"

std::string MainWindow::parentOf(const std::string &path) {
    const auto slash = path.rfind('/');
    return slash == std::string::npos ? "" : path.substr(0, slash);
}

void MainWindow::goBack() {
    if (pages->currentIndex() == 1) {
        forwardStack.push_back({folder, note});
        showLibrary(folder);
    } else if (!galleryFolder.empty()) {
        const std::string left = galleryFolder;
        forwardStack.push_back({left, ""});
        galleryFolder = parentOf(left);
        showLibrary(left);
    }
}

void MainWindow::goForward() {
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

void MainWindow::goHome() {
    forwardStack.clear();
    galleryFolder.clear();
    showLibrary();
}

// The selected folder, or the folder holding the selected note.
std::string MainWindow::selectedFolder() const {
    if (sidebarActive()) {
        const auto picked = sidebar->selectedItems();
        if (picked.isEmpty()) return {};
        return picked[0]->data(0, Qt::UserRole).toString().toStdString();
    }
    if (pages->currentIndex() == 1) return folder;  // editing: use its folder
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

void MainWindow::createFolder(std::string parent) {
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
        sidebarOpen.insert(str(parent));
        libraryChanged(path);
    });
}

void MainWindow::buildLibrary() {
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
    layout->setSpacing(0);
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

void MainWindow::buildGallery() {
    auto *page = new QWidget;
    auto *layout = new QVBoxLayout(page);
    galleryTitle = new QLabel;
    galleryTitle->setTextFormat(Qt::PlainText);
    galleryTitle->setObjectName("heading");
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);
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

void MainWindow::addTile(bool isFolder, const QString &label,
                 const std::string &path, const std::string &noteName) {
    auto *item = new QListWidgetItem(drawIcon(isFolder), label, gallery);
    item->setData(Qt::UserRole, str(path));
    item->setData(Qt::UserRole + 1, str(noteName));
    item->setToolTip(label);
}

void MainWindow::fillGallery(const std::string &select) {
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
void MainWindow::showLibrary(const std::string &select) {
    refreshSidebar();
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

void MainWindow::addFolder(QTreeWidgetItem *parent, const std::string &path,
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

void MainWindow::createNote(const std::string &target, const std::string &text) {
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
