#include "MainWindow.h"

// Templates are ordinary notes in the Templates folder, so they can be
// edited in the app. They are only created if the folder is missing.
void MainWindow::seedTemplates() {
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

void MainWindow::fillTemplateMenu() {
    templateMenu->clear();
    guard([&] {
        for (const std::string &name : store.notes(kTemplates)) {
            connect(templateMenu->addAction(str(name)), &QAction::triggered,
                    this, [this, name] { newFromTemplate(name); });
        }
    });
}

void MainWindow::newFromTemplate(const std::string &name) {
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

void MainWindow::toggleTerminal() {
    showTerminal(terminal->isHidden());
}

void MainWindow::showTerminal(bool show) {
    terminal->setVisible(show);
    terminalAct->setText(show ? "Hide Terminal" : "Show Terminal");
    terminalAct->setIconText("Terminal");
    if (show) terminal->focusInput();
}

// Wraps a path in quotes so the shell reads it as one word.
QString MainWindow::quoted(QString path) {
    return "'" + path.replace("'", "'\\''") + "'";
}

// The command for the open note, or empty if it cannot be run.
QString MainWindow::runCommand(const QString &path) const {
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
void MainWindow::runFile() {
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
std::unique_ptr<QTextDocument> MainWindow::printableCopy() const {
    if (richNote)
        return std::unique_ptr<QTextDocument>(rich->document()->clone());
    auto copy = std::make_unique<QTextDocument>();
    QFont font = editor->font();
    if (font.pointSize() > 12) font.setPointSize(12);
    copy->setDefaultFont(font);
    copy->setPlainText(editor->toPlainText());
    return copy;
}

// Returns false if the file could not be written.
bool MainWindow::exportPdf(const QString &path) {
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

void MainWindow::choosePdf() {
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

void MainWindow::printNote() {
    QPrinter printer(QPrinter::HighResolution);
    printer.setDocName(str(note));
    QPrintDialog dialog(&printer, this);
    if (dialog.exec() == QDialog::Accepted) printableCopy()->print(&printer);
}
