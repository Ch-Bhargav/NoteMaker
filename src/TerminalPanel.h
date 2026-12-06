#pragma once

// A command panel: runs shell commands and shows their output. It is not a
// full terminal, so full-screen programs such as vim or top will not work.

#include <QDir>
#include <QFile>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QProcess>
#include <QPushButton>
#include <QRegularExpression>
#include <QStringDecoder>
#include <QVBoxLayout>

#include <csignal>
#include <unistd.h>

class TerminalPanel : public QWidget {
public:
    TerminalPanel() {
        const QFont mono = QFontDatabase::systemFont(QFontDatabase::FixedFont);
        auto *layout = new QVBoxLayout(this);
        layout->setContentsMargins(0, 0, 0, 0);
        layout->setSpacing(0);

        auto *top = new QHBoxLayout;
        top->setContentsMargins(10, 4, 10, 4);
        where = new QLabel;
        where->setObjectName("status");
        where->setTextFormat(Qt::PlainText);
        top->addWidget(where, 1);
        stopButton = new QPushButton("Stop");
        auto *clear = new QPushButton("Clear");
        for (QPushButton *b : {stopButton, clear}) {
            b->setAutoDefault(false);
            top->addWidget(b);
        }

        output = new QPlainTextEdit;
        output->setReadOnly(true);
        output->setFont(mono);
        output->setMaximumBlockCount(5000);
        input = new QLineEdit;
        input->setFont(mono);

        layout->addLayout(top);
        layout->addWidget(output);
        layout->addWidget(input);

        process = new QProcess(this);
        process->setProcessChannelMode(QProcess::MergedChannels);
        // Its own process group, so Stop also ends anything it started.
        process->setChildProcessModifier([] { ::setpgid(0, 0); });
        QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
        env.insert("TERM", "dumb");
        process->setProcessEnvironment(env);

        connect(process, &QProcess::readyRead, this, [this] { readOutput(); });
        connect(process, &QProcess::finished, this,
                [this](int code, QProcess::ExitStatus status) {
                    readOutput();
                    if (status == QProcess::CrashExit) write("\n[stopped]\n");
                    else if (code != 0) write(QString("\n[exit code %1]\n").arg(code));
                    setRunning(false);
                });
        connect(process, &QProcess::errorOccurred, this,
                [this](QProcess::ProcessError error) {
                    if (error != QProcess::FailedToStart) return;
                    write("Could not start the shell.\n");
                    setRunning(false);
                });
        connect(input, &QLineEdit::returnPressed, this, [this] { submit(); });
        connect(stopButton, &QPushButton::clicked, this, [this] { stop(); });
        connect(clear, &QPushButton::clicked, output, &QPlainTextEdit::clear);

        directory = QDir::homePath();
        setRunning(false);
    }

    ~TerminalPanel() override {
        process->disconnect(this);
        stop();
        process->waitForFinished(1000);
    }

    bool isRunning() const { return process->state() != QProcess::NotRunning; }
    QString text() const { return output->toPlainText(); }
    QString currentDirectory() const { return directory; }
    void focusInput() { input->setFocus(); }

    void setDirectory(const QString &path) {
        if (isRunning()) return;
        directory = path;
        setRunning(false);  // redraws the path
    }

    // Starts a shell command in the current directory.
    void run(const QString &command) {
        if (isRunning()) {
            write("\n[a command is already running: press Stop first]\n");
            return;
        }
        write("$ " + command + "\n");
        const QString shell =
            QFile::exists("/bin/zsh") ? "/bin/zsh" : "/bin/sh";
        process->setWorkingDirectory(directory);
        decoder = QStringDecoder(QStringDecoder::Utf8);
        setRunning(true);
        // A login shell, so tools installed with Homebrew are found.
        process->start(shell, {"-l", "-c", command});
    }

    void stop() {
        if (!isRunning()) return;
        const qint64 pid = process->processId();
        if (pid > 0) ::kill(-static_cast<pid_t>(pid), SIGKILL);
        process->kill();
    }

    // Typed text is a command, or input for the program that is running.
    void submit() {
        const QString line = input->text();
        input->clear();
        if (isRunning()) {
            write(line + "\n");
            process->write((line + "\n").toUtf8());
            return;
        }
        const QString command = line.trimmed();
        if (command.isEmpty()) return;
        if (command == "clear") output->clear();
        else if (!changeDirectory(command)) run(command);
    }

    void type(const QString &line) { input->setText(line); submit(); }

private:
    QPlainTextEdit *output;
    QLineEdit *input;
    QLabel *where;
    QPushButton *stopButton;
    QProcess *process;
    QString directory;
    QStringDecoder decoder{QStringDecoder::Utf8};

    // Each command gets a new shell, so a plain "cd" is handled here.
    bool changeDirectory(const QString &command) {
        if (command != "cd" && !command.startsWith("cd ")) return false;
        if (command.contains(QRegularExpression("[;&|]"))) return false;
        QString target = command.mid(2).trimmed();
        if (target.size() > 1 && (target.startsWith('"') || target.startsWith('\'')) &&
            target.endsWith(target.front()))
            target = target.mid(1, target.size() - 2);
        if (target.isEmpty() || target == "~") target = QDir::homePath();
        else if (target.startsWith("~/")) target = QDir::homePath() + target.mid(1);
        const QString full = QDir::cleanPath(QDir(directory).absoluteFilePath(target));
        write("$ " + command + "\n");
        if (QDir(full).exists()) setDirectory(full);
        else write("cd: no such directory: " + target + "\n");
        return true;
    }

    void readOutput() {
        QString text = decoder(process->readAll());
        static const QRegularExpression colours("\x1b\\[[0-9;?]*[A-Za-z]");
        write(text.remove(colours));
    }

    void write(const QString &text) {
        QTextCursor cursor(output->document());
        cursor.movePosition(QTextCursor::End);
        cursor.insertText(text);
        output->setTextCursor(cursor);
        output->ensureCursorVisible();
    }

    void setRunning(bool running) {
        stopButton->setEnabled(running);
        where->setText((running ? "Running in  " : "Terminal  —  ") + directory);
        input->setPlaceholderText(running
            ? "Type input for the running program, then press Enter"
            : "Type a command, then press Enter");
    }
};
