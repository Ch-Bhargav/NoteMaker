#include "MainWindow.h"

#include <functional>

namespace {

// A tree that reports clicks, and whether they landed on the label (not on
// the expand arrow), so folders can open and close with one click.
class SidebarTree : public QTreeWidget {
public:
    std::function<void(QTreeWidgetItem *, bool)> onClick;

protected:
    void mouseReleaseEvent(QMouseEvent *event) override {
        QTreeWidget::mouseReleaseEvent(event);
        if (event->button() != Qt::LeftButton || !onClick) return;
        if (QTreeWidgetItem *item = itemAt(event->pos()))
            onClick(item, event->pos().x() >= visualItemRect(item).left());
    }
};

}  // namespace

void MainWindow::buildSidebar() {
    sidebarBox = new QWidget;
    auto *box = new QVBoxLayout(sidebarBox);
    box->setContentsMargins(0, 0, 0, 0);
    box->setSpacing(0);
    auto *title = new QLabel("LIBRARY");
    title->setObjectName("paneTitle");

    auto *view = new SidebarTree;
    sidebar = view;
    sidebar->setObjectName("sidebar");
    sidebar->setHeaderHidden(true);
    sidebar->setIconSize(QSize(18, 18));
    sidebar->setIndentation(16);
    sidebar->setContextMenuPolicy(Qt::CustomContextMenu);
    box->addWidget(title);
    box->addWidget(sidebar);
    sidebarBox->setMinimumWidth(160);
    sidebarWanted =
        QSettings("NoteMaker", "NoteMaker").value("sidebar", true).toBool();
    sidebarBox->setVisible(false);  // shown only while a note is open

    view->onClick = [this](QTreeWidgetItem *item, bool onLabel) {
        const QString name = item->data(0, Qt::UserRole + 1).toString();
        const QString path = item->data(0, Qt::UserRole).toString();
        if (name.isEmpty()) {
            if (onLabel) item->setExpanded(!item->isExpanded());
            return;
        }
        // Queued: opening a note rebuilds the tree this item belongs to.
        QTimer::singleShot(0, this, [this, path, name] {
            folder = path.toStdString();
            forwardStack.clear();
            openNote(name.toStdString());
        });
    };
    connect(sidebar, &QTreeWidget::itemExpanded, this,
            [this](QTreeWidgetItem *item) {
                sidebarOpen.insert(item->data(0, Qt::UserRole).toString());
            });
    connect(sidebar, &QTreeWidget::itemCollapsed, this,
            [this](QTreeWidgetItem *item) {
                sidebarOpen.remove(item->data(0, Qt::UserRole).toString());
            });
    connect(sidebar, &QTreeWidget::itemSelectionChanged, this,
            [this] { updateActions(); });
    connect(sidebar, &QTreeWidget::customContextMenuRequested, this,
            [this](const QPoint &pos) {
                sidebar->setFocus();
                if (QTreeWidgetItem *item = sidebar->itemAt(pos))
                    sidebar->setCurrentItem(item);
                else
                    sidebar->clearSelection();
                showItemMenu(sidebar->viewport()->mapToGlobal(pos));
            });
}

// Redraws the whole tree, keeping the scroll position and open folders.
void MainWindow::refreshSidebar() {
    if (!sidebar) return;
    const int scroll = sidebar->verticalScrollBar()->value();
    {
        QSignalBlocker block(sidebar);
        sidebar->clear();
        guard([&] {
            for (const std::string &f : store.folders())
                addSidebarFolder(sidebar->invisibleRootItem(), f, str(f));
        });
    }
    sidebar->verticalScrollBar()->setValue(scroll);
}

void MainWindow::addSidebarFolder(QTreeWidgetItem *parent,
                                  const std::string &path,
                                  const QString &name) {
    auto *item = new QTreeWidgetItem(parent, {name});
    item->setIcon(0, drawIcon(true));
    item->setData(0, Qt::UserRole, str(path));
    for (const std::string &sub : store.folders(path))
        addSidebarFolder(item, path + "/" + sub, str(sub));
    for (const std::string &n : store.notes(path)) {
        auto *file = new QTreeWidgetItem(item, {str(n)});
        file->setIcon(0, drawIcon(false));
        file->setData(0, Qt::UserRole, str(path));
        file->setData(0, Qt::UserRole + 1, str(n));
        // Mark the note that is showing in the editor.
        if (!tabs.empty() && path == folder && n == note) {
            file->setSelected(true);
            sidebar->setCurrentItem(file);
        }
    }
    item->setExpanded(sidebarOpen.contains(str(path)));
}

void MainWindow::toggleSidebar() {
    const bool show = !sidebarWanted;
    sidebarWanted = show;
    applySidebar();
    sidebarAct->setText(show ? "Hide Sidebar" : "Show Sidebar");
    QSettings("NoteMaker", "NoteMaker").setValue("sidebar", show);
}

// The sidebar belongs to the editor page; the library views don't show it.
void MainWindow::applySidebar() {
    sidebarBox->setVisible(sidebarWanted && pages->currentIndex() == 1);
}

// Menu actions follow the sidebar only while it has the keyboard focus.
bool MainWindow::sidebarActive() const {
    return sidebar && sidebarBox->isVisible() && sidebar->hasFocus();
}

// After a change on disk: redraw whichever views are showing.
void MainWindow::libraryChanged(const std::string &select) {
    if (pages->currentIndex() == 1) refreshSidebar();  // stay in the editor
    else showLibrary(select);
}
