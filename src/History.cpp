#include "MainWindow.h"

// The draft holds the folder, the note name, then the unsaved content.
void MainWindow::writeDraft() {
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
void MainWindow::offerRecovery() {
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

void MainWindow::dropDraft() {
    QFile::remove(draftPath);
    draftWritten = false;
}

// Every save ever logged for this note, newest first.
void MainWindow::showHistory() {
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
