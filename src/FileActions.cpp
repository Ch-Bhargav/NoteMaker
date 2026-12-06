#include "MainWindow.h"

bool MainWindow::isBuiltIn(const std::string &path) {
    return path == NoteStore::kMisc || path == kTemplates;
}

// The selected item. An empty note means a folder is selected.
bool MainWindow::selectedEntry(std::string &inFolder, std::string &noteName) const {
    QString path, name;
    if (sidebarActive()) {
        const auto picked = sidebar->selectedItems();
        if (picked.isEmpty()) return false;
        path = picked[0]->data(0, Qt::UserRole).toString();
        name = picked[0]->data(0, Qt::UserRole + 1).toString();
    } else if (pages->currentIndex() == 1) {
        return false;  // the editor has no selection of its own
    } else if (pages->currentIndex() == 2) {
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

void MainWindow::refreshAfterChange(const std::string &select) {
    forwardStack.clear();  // old paths may no longer exist
    libraryChanged(select);
}

void MainWindow::renameSelected() {
    std::string f, n;
    if (!selectedEntry(f, n)) return;
    if (noteIsOpen(f, n)) {
        QMessageBox::information(this, "Note is open",
                                 "Close the open tab first, then try again.");
        return;
    }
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

void MainWindow::listFolders(const std::string &parent, QStringList &out) const {
    for (const std::string &sub : store.folders(parent)) {
        const std::string path = parent.empty() ? sub : parent + "/" + sub;
        out << str(path);
        listFolders(path, out);
    }
}

void MainWindow::moveSelected() {
    std::string f, n;
    if (!selectedEntry(f, n)) return;
    if (noteIsOpen(f, n)) {
        QMessageBox::information(this, "Note is open",
                                 "Close the open tab first, then try again.");
        return;
    }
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

void MainWindow::trash(const std::filesystem::path &path) {
    if (!QFile::moveToTrash(QString::fromStdString(path.u8string())))
        throw std::runtime_error("Could not move to Trash: " +
                                 path.filename().u8string());
}

void MainWindow::trashSelected() {
    std::string f, n;
    if (!selectedEntry(f, n)) return;
    if (noteIsOpen(f, n)) {
        QMessageBox::information(this, "Note is open",
                                 "Close the open tab first, then try again.");
        return;
    }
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
            const auto commitLog = store.commitsLogPath(f, n);
            if (std::filesystem::exists(commitLog)) trash(commitLog);
            const auto commits = store.commitsPath(f, n);
            if (std::filesystem::exists(commits)) trash(commits);
        }
    });
    // Redraw even after an error, to show what is really on disk.
    std::string back = n.empty() ? parentOf(f) : f;
    refreshAfterChange(back);
}

void MainWindow::collectNotes(const std::string &parent, QList<Searchable> &out) const {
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
void MainWindow::searchLibrary() {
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
