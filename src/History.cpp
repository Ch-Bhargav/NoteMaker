#include "MainWindow.h"

// The draft file lists every tab with unsaved changes: for each one the
// folder, the note name, the length of its content in bytes, then the content.
void MainWindow::writeDraft() {
    QByteArray data = "NMDRAFT2\n";
    int count = 0;
    for (const Tab &t : tabs) {
        if (!isDirty(t)) continue;
        const QByteArray content =
            (t.isRich ? t.richEd->toHtml() : t.codeEd->toPlainText()).toUtf8();
        data += QByteArray::fromStdString(t.folder) + "\n" +
                QByteArray::fromStdString(t.note) + "\n" +
                QByteArray::number(content.size()) + "\n" + content + "\n";
        ++count;
    }
    if (count == 0) {
        if (draftWritten) dropDraft();  // for example, after Undo or Save
        return;
    }
    QSaveFile file(draftPath);
    if (file.open(QIODevice::WriteOnly) && file.write(data) == data.size() &&
        file.commit()) {
        draftWritten = true;
    } else {
        status->setText("Warning: the recovery draft could not be written");
    }
}

// Called once at launch, in case the app closed with unsaved text.
void MainWindow::offerRecovery() {
    QFile file(draftPath);
    if (!file.open(QIODevice::ReadOnly)) return;
    const QByteArray all = file.readAll();
    file.close();
    if (!all.startsWith("NMDRAFT2\n")) return;

    struct Saved { QString folder, name, content; };
    QList<Saved> entries;
    int pos = 9;
    bool bad = false;
    auto line = [&]() {
        const int end = all.indexOf('\n', pos);
        if (end < 0) { bad = true; return QByteArray(); }
        const QByteArray text = all.mid(pos, end - pos);
        pos = end + 1;
        return text;
    };
    while (!bad && pos < all.size()) {
        Saved e;
        e.folder = QString::fromUtf8(line());
        e.name = QString::fromUtf8(line());
        bool ok = false;
        const int length = line().toInt(&ok);
        if (bad || !ok || length < 0 || pos + length > all.size()) { bad = true; break; }
        e.content = QString::fromUtf8(all.mid(pos, length));
        pos += length + 1;
        if (!e.folder.isEmpty() && !e.name.isEmpty()) entries << e;
    }
    if (bad || entries.isEmpty()) return;

    const QString question = entries.size() == 1
        ? "NoteMaker closed before \"" + entries[0].name + "\" in " +
              entries[0].folder + " was saved. Recover the unsaved changes?"
        : QString("NoteMaker closed with unsaved changes in %1 notes. "
                  "Recover them?").arg(entries.size());
    if (QMessageBox::question(this, "Recover unsaved changes", question,
                              QMessageBox::Yes | QMessageBox::No,
                              QMessageBox::Yes) != QMessageBox::Yes) {
        dropDraft();
        return;
    }
    for (const Saved &e : entries) {
        QString name = e.name;
        const std::string target = e.folder.toStdString();
        guard([&] {
            folder = target;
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
            if (note != name.toStdString()) return;  // could not open: keep the draft
            if (richNote) rich->setHtml(e.content);
            else editor->setPlainText(e.content);
            doc()->setModified(true);
            draftWritten = true;
            updateStatus();
        });
    }
}

void MainWindow::dropDraft() {
    QFile::remove(draftPath);
    draftWritten = false;
}

// Every save ever logged for this note, newest first.
void MainWindow::showHistory() {
    guard([&] {
        const auto log = store.history(folder, note);
        const bool versioned = store.isVersioned(folder);
        const auto commitLog = versioned ? store.commits(folder, note)
                                         : std::vector<CommitEntry>{};
        QDialog dialog(this);
        dialog.setWindowTitle(
            QString("Save History (%1 %2)").arg(log.size())
                .arg(log.size() == 1 ? "entry" : "entries"));
        dialog.resize(680, 350);

        auto *table = new QTableWidget(static_cast<int>(log.size()), 5);
        table->setHorizontalHeaderLabels({"Date", "Time", "Author", "Action", "Committed"});
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        table->horizontalHeader()->setStretchLastSection(true);
        int row = 0;
        for (auto e = log.rbegin(); e != log.rend(); ++e, ++row) {
            table->setItem(row, 0, new QTableWidgetItem(str(e->date)));
            table->setItem(row, 1, new QTableWidgetItem(str(e->time)));
            table->setItem(row, 2, new QTableWidgetItem(str(e->editor)));
            table->setItem(row, 3, new QTableWidgetItem(str(e->action)));
            // Was this save committed? "-" means the folder has no version control.
            QString committed = versioned ? "No" : "-";
            const long position = static_cast<long>(log.rend() - e) - 1;
            QStringList made;
            for (std::size_t c = 0; c < commitLog.size(); ++c)
                if (commitLog[c].save == position)
                    made << QString("#%1 %2").arg(c + 1).arg(str(commitLog[c].message));
            if (!made.isEmpty()) committed = "Yes: " + made.join(", ");
            table->setItem(row, 4, new QTableWidgetItem(committed));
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
                hint->setText(versioned ? "No copy was kept for this older save."
                                        : "Copies are kept only in folders with version control.");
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
void MainWindow::showVersion(std::size_t index, const HistoryEntry &entry,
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
void MainWindow::restoreVersion(std::size_t index) {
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
