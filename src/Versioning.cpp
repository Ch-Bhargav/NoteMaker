#include "MainWindow.h"

// Optional version control, per folder: turn it on, commit, look at the
// commits and go back to one. Folders without it keep only the save log.

// Turns version control on for the selected folder, or for the folder of the
// open note when nothing is selected.
void MainWindow::initVersionControl() {
    std::string f, n;
    if (!selectedEntry(f, n)) f = folder;
    guard([&] {
        if (store.isVersioned(f)) {
            QMessageBox::information(this, "Version control",
                                     "This folder already has version control.");
            return;
        }
        const QString name = f.empty() ? QString(NoteStore::kMisc) : str(f);
        if (QMessageBox::question(
                this, "Turn on version control",
                "Turn on version control for \"" + name + "\"?\n\n"
                "From now on its notes keep a copy of every save, and you can "
                "commit and go back to earlier commits. Folders inside it are "
                "included.",
                QMessageBox::Yes | QMessageBox::Cancel,
                QMessageBox::Yes) != QMessageBox::Yes)
            return;
        store.initVersioning(f);
        status->setText("Version control is on for " + name + ".");
    });
    libraryChanged(f);
}

// Saves a snapshot of the open note with a message.
void MainWindow::commitNote() {
    if (pages->currentIndex() != 1 || note.empty()) return;
    if (!store.isVersioned(folder)) {
        if (QMessageBox::question(
                this, "Commit",
                "This folder doesn't have version control yet. Turn it on?",
                QMessageBox::Yes | QMessageBox::Cancel,
                QMessageBox::Yes) != QMessageBox::Yes)
            return;
        bool failed = false;
        guard([&] { store.initVersioning(folder); });
        failed = !store.isVersioned(folder);
        if (failed) return;
    }
    // Only saved text can be committed.
    if (doc()->isModified() && !save()) return;
    bool ok = false;
    const QString message = QInputDialog::getText(
        this, "Commit", "Message (what changed?):", QLineEdit::Normal, "", &ok)
        .trimmed();
    if (!ok) return;
    if (message.isEmpty()) {
        QMessageBox::warning(this, "Not committed", "Please enter a message.");
        return;
    }
    const std::string author = askAuthor();
    if (author.empty()) return;
    guard([&] {
        const std::size_t index =
            store.commit(folder, note, message.toStdString(), author);
        status->setText(QString("Committed #%1: %2").arg(index + 1).arg(message));
    });
}

// Lists the commits of the open note. View shows one; Revert puts it in the
// editor, and nothing changes on disk until Save.
void MainWindow::showCommits() {
    if (pages->currentIndex() != 1 || note.empty()) return;
    guard([&] {
        if (!store.isVersioned(folder)) {
            QMessageBox::information(
                this, "Commit history",
                "This folder doesn't have version control. Use Version > Turn "
                "On Version Control, then commit.");
            return;
        }
        const auto log = store.commits(folder, note);
        QDialog dialog(this);
        dialog.setWindowTitle(QString("Commits (%1)").arg(log.size()));
        dialog.resize(600, 350);

        auto *table = new QTableWidget(static_cast<int>(log.size()), 5);
        table->setHorizontalHeaderLabels({"#", "Date", "Time", "Author", "Message"});
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->horizontalHeader()->setStretchLastSection(true);
        table->verticalHeader()->hide();
        int row = 0;
        for (std::size_t i = log.size(); i-- > 0; ++row) {  // newest first
            const CommitEntry &e = log[i];
            table->setItem(row, 0, new QTableWidgetItem(QString::number(i + 1)));
            table->setItem(row, 1, new QTableWidgetItem(str(e.date)));
            table->setItem(row, 2, new QTableWidgetItem(str(e.time)));
            table->setItem(row, 3, new QTableWidgetItem(str(e.editor)));
            table->setItem(row, 4, new QTableWidgetItem(str(e.message)));
        }
        table->setSelectionBehavior(QAbstractItemView::SelectRows);
        table->setSelectionMode(QAbstractItemView::SingleSelection);

        auto *layout = new QVBoxLayout(&dialog);
        layout->addWidget(table);
        auto *buttons = new QHBoxLayout;
        auto *hint = new QLabel(log.empty() ? "No commits yet. Use Version > Commit."
                                            : "Select a commit to view or revert to it.");
        hint->setObjectName("status");
        buttons->addWidget(hint);
        buttons->addStretch();
        auto *view = button("View", buttons);
        auto *revert = button("Revert", buttons);
        layout->addLayout(buttons);

        // Rows run newest first; commit numbers run oldest first.
        auto chosen = [&] {
            return log.size() - 1 - static_cast<std::size_t>(table->currentRow());
        };
        auto update = [&] {
            const bool any = table->currentRow() >= 0;
            view->setEnabled(any);
            revert->setEnabled(any);
        };
        connect(table, &QTableWidget::currentCellChanged, &dialog,
                [&](int, int, int, int) { update(); });
        update();

        std::size_t wanted = 0;
        bool reverting = false;
        connect(revert, &QPushButton::clicked, &dialog, [&] {
            wanted = chosen();
            reverting = true;
            dialog.accept();
        });
        connect(view, &QPushButton::clicked, &dialog, [&] {
            guard([&] {
                const QString content =
                    QString::fromStdString(store.loadCommit(folder, note, chosen()));
                QDialog show(&dialog);
                show.setWindowTitle(QString("Commit #%1").arg(chosen() + 1));
                show.resize(600, 420);
                auto *text = new QTextEdit;
                text->setReadOnly(true);
                if (richNote && isHtml(content)) {
                    text->setHtml(content);
                } else {
                    text->setFont(editor->font());
                    text->setPlainText(content);
                }
                (new QVBoxLayout(&show))->addWidget(text);
                show.exec();
            });
        });

        dialog.exec();
        if (reverting) revertToCommit(wanted);
    });
}

void MainWindow::revertToCommit(std::size_t index) {
    if (doc()->isModified() &&
        QMessageBox::question(
            this, "Revert",
            "Replace your unsaved changes with the committed version?",
            QMessageBox::Yes | QMessageBox::Cancel,
            QMessageBox::Cancel) != QMessageBox::Yes)
        return;
    guard([&] {
        const QString content =
            QString::fromStdString(store.loadCommit(folder, note, index));
        if (richNote && isHtml(content)) rich->setHtml(content);
        else if (richNote) rich->setPlainText(content);
        else editor->setPlainText(content);
        doc()->setModified(true);
        updateTitle();
        updateStatus();
        status->setText(QString("Reverted to commit #%1. Press Cmd+S to keep it.")
                            .arg(index + 1));
    });
}
