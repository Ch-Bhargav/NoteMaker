#pragma once

// Programming help for the plain editor: bracket pairs, indentation, matching
// brackets, syntax colouring and word suggestions. It switches on for code
// files only, so ordinary text files behave as before.

#include <QAbstractItemView>
#include <QCompleter>
#include <QKeyEvent>
#include <QPlainTextEdit>
#include <QRegularExpression>
#include <QScrollBar>
#include <QSet>
#include <QStringListModel>
#include <QSyntaxHighlighter>
#include <QTextBlock>

inline QStringList keywordsFor(const QString &lang) {
    QString words;
    if (lang == "cpp" || lang == "h")
        words = "auto bool break case catch char class const constexpr continue "
                "default delete do double else enum explicit false float for "
                "friend if include inline int long namespace new nullptr "
                "operator override private protected public return short signed "
                "sizeof static struct switch template this throw true try "
                "typedef typename union unsigned using virtual void volatile "
                "while std string vector";
    else if (lang == "java")
        words = "abstract boolean break byte case catch char class continue "
                "default do double else enum extends false final finally float "
                "for if implements import instanceof int interface long new null "
                "package private protected public return short static super "
                "switch synchronized this throw throws true try void volatile "
                "while var String System";
    else if (lang == "js")
        words = "async await break case catch class const continue default "
                "delete do else export extends false finally for function if "
                "import in instanceof let new null of return super switch this "
                "throw true try typeof undefined var void while yield console";
    else if (lang == "py")
        words = "False None True and as assert async await break class continue "
                "def del elif else except finally for from global if import in "
                "is lambda nonlocal not or pass raise return try while with "
                "yield print range self";
    else if (lang == "sql")
        words = "SELECT FROM WHERE INSERT INTO VALUES UPDATE SET DELETE CREATE "
                "TABLE ALTER DROP JOIN LEFT RIGHT INNER OUTER ON GROUP BY ORDER "
                "HAVING LIMIT AND OR NOT NULL IS IN AS DISTINCT UNION PRIMARY "
                "KEY FOREIGN REFERENCES COUNT SUM AVG MIN MAX";
    else if (lang == "sh")
        words = "if then else elif fi for while do done case esac function "
                "echo exit return export local";
    else if (lang == "json" || lang == "yaml")
        words = "true false null";
    return words.split(' ', Qt::SkipEmptyParts);
}

class Highlighter : public QSyntaxHighlighter {
public:
    explicit Highlighter(QTextDocument *document)
        : QSyntaxHighlighter(document) {}

    void setLanguage(const QString &language, bool dark) {
        lang = language;
        const QStringList list = keywordsFor(lang);
        words = QSet<QString>(list.begin(), list.end());
        keyword.setForeground(QColor(dark ? "#c792ea" : "#8b2fc9"));
        keyword.setFontWeight(QFont::Bold);
        string.setForeground(QColor(dark ? "#a5d6a7" : "#1b7f3b"));
        number.setForeground(QColor(dark ? "#ffb86c" : "#b35900"));
        comment.setForeground(QColor(dark ? "#7f848e" : "#6a737d"));
        comment.setFontItalic(true);
        rehighlight();
    }

protected:
    void highlightBlock(const QString &text) override {
        setCurrentBlockState(0);
        if (lang.isEmpty()) return;
        const bool cStyle = lang == "cpp" || lang == "h" || lang == "java" ||
                            lang == "js";
        const QString lineComment =
            cStyle ? "//" : lang == "sql" ? "--"
            : (lang == "py" || lang == "sh" || lang == "yaml") ? "#" : "";
        const bool blocks = cStyle || lang == "sql";

        int i = 0;
        // Continue a comment or Python """string""" from the line above.
        const int open = previousBlockState();
        if (open > 0) {
            const QString end = open == 1 ? "*/" : open == 2 ? "\"\"\"" : "'''";
            const int at = text.indexOf(end);
            const int stop = at < 0 ? text.size() : at + end.size();
            setFormat(0, stop, open == 1 ? comment : string);
            if (at < 0) { setCurrentBlockState(open); return; }
            i = stop;
        }
        while (i < text.size()) {
            const QChar c = text[i];
            const QStringView rest = QStringView(text).mid(i);
            int state = 0;
            QString end;
            if (blocks && rest.startsWith(u"/*")) { state = 1; end = "*/"; }
            else if (lang == "py" && rest.startsWith(u"\"\"\"")) { state = 2; end = "\"\"\""; }
            else if (lang == "py" && rest.startsWith(u"'''")) { state = 3; end = "'''"; }
            if (state) {
                const int at = text.indexOf(end, i + end.size());
                const int stop = at < 0 ? text.size() : at + end.size();
                setFormat(i, stop - i, state == 1 ? comment : string);
                if (at < 0) { setCurrentBlockState(state); return; }
                i = stop;
            } else if (!lineComment.isEmpty() && rest.startsWith(lineComment)) {
                setFormat(i, text.size() - i, comment);
                return;
            } else if (c == '"' || c == '\'' || c == '`') {
                int j = i + 1;
                while (j < text.size() && text[j] != c) j += text[j] == '\\' ? 2 : 1;
                j = qMin<int>(j + 1, text.size());
                setFormat(i, j - i, string);
                i = j;
            } else if (c.isLetterOrNumber() || c == '_') {
                int j = i;
                while (j < text.size() && (text[j].isLetterOrNumber() || text[j] == '_')) ++j;
                const QString word = text.mid(i, j - i);
                if (c.isDigit()) setFormat(i, j - i, number);
                else if (words.contains(lang == "sql" ? word.toUpper() : word))
                    setFormat(i, j - i, keyword);
                i = j;
            } else {
                ++i;
            }
        }
    }

private:
    QString lang;
    QSet<QString> words;
    QTextCharFormat keyword, string, number, comment;
};

class SmartEditor : public QPlainTextEdit {
public:
    SmartEditor() {
        highlighter = new Highlighter(document());
        completer = new QCompleter(this);
        model = new QStringListModel(completer);
        completer->setModel(model);
        completer->setWidget(this);
        completer->setCaseSensitivity(Qt::CaseSensitive);
        completer->setCompletionMode(QCompleter::PopupCompletion);
        QObject::connect(completer, qOverload<const QString &>(&QCompleter::activated),
                         this, [this](const QString &word) {
            QTextCursor cursor = textCursor();
            cursor.insertText(word.mid(completer->completionPrefix().size()));
            setTextCursor(cursor);
        });
        QObject::connect(this, &QPlainTextEdit::cursorPositionChanged, this,
                         [this] { markBrackets(); });
    }

    // The file extension without its dot. Anything else turns help off.
    void setLanguage(const QString &extension) {
        static const QStringList code = {"cpp", "h", "java", "js", "py", "sql",
                                         "sh", "json", "xml", "html", "yaml"};
        lang = code.contains(extension) ? extension : QString();
        completer->popup()->hide();
        highlighter->setLanguage(lang, palette().color(QPalette::Base).lightness() < 128);
        markBrackets();
    }

    QCompleter *suggestions() const { return completer; }

protected:
    void keyPressEvent(QKeyEvent *event) override {
        if (completer->popup()->isVisible()) {
            switch (event->key()) {  // these belong to the suggestion list
            case Qt::Key_Enter: case Qt::Key_Return: case Qt::Key_Escape:
            case Qt::Key_Tab: case Qt::Key_Backtab:
                event->ignore();
                return;
            default: break;
            }
        }
        if (lang.isEmpty() || isReadOnly() ||
            (event->modifiers() & (Qt::ControlModifier | Qt::MetaModifier))) {
            QPlainTextEdit::keyPressEvent(event);
            return;
        }
        const bool handled = typedPair(event) || indentKey(event);
        if (!handled) QPlainTextEdit::keyPressEvent(event);
        suggest(handled ? QString() : event->text());
    }

private:
    static constexpr int kIndent = 4;
    QString lang;
    Highlighter *highlighter;
    QCompleter *completer;
    QStringListModel *model;

    QChar charAt(int position) const {
        if (position < 0 || position >= document()->characterCount() - 1) return {};
        return document()->characterAt(position);
    }

    static QChar closerFor(QChar open) {
        if (open == '(') return ')';
        if (open == '[') return ']';
        if (open == '{') return '}';
        if (open == '"' || open == '\'' || open == '`') return open;
        return {};
    }

    bool typedPair(QKeyEvent *event) {
        QTextCursor cursor = textCursor();
        const int at = cursor.position();
        const QChar next = charAt(at), before = charAt(at - 1);

        if (event->key() == Qt::Key_Backspace) {
            if (cursor.hasSelection() || before.isNull() ||
                closerFor(before).isNull() || closerFor(before) != next)
                return false;
            cursor.beginEditBlock();
            cursor.deleteChar();
            cursor.deletePreviousChar();
            cursor.endEditBlock();
            return true;
        }
        if (event->text().size() != 1) return false;
        const QChar typed = event->text()[0];
        const QChar closer = closerFor(typed);

        // Wrap selected text in the pair.
        if (cursor.hasSelection()) {
            if (closer.isNull()) return false;
            const QString inside = cursor.selectedText();
            cursor.insertText(typed + inside + closer);
            cursor.setPosition(cursor.position() - 1 - inside.size());
            cursor.setPosition(cursor.position() + inside.size(), QTextCursor::KeepAnchor);
            setTextCursor(cursor);
            return true;
        }
        // Typing over a closer that is already there just steps past it.
        if (typed == next && QString(")]}\"'`").contains(typed)) {
            cursor.movePosition(QTextCursor::Right);
            setTextCursor(cursor);
            return true;
        }
        // A closing brace on an empty line moves back one level.
        if (typed == '}') {
            const QString lead = cursor.block().text().left(cursor.positionInBlock());
            if (lead.size() >= kIndent && lead.trimmed().isEmpty()) {
                cursor.beginEditBlock();
                for (int i = 0; i < kIndent; ++i) cursor.deletePreviousChar();
                cursor.insertText("}");
                cursor.endEditBlock();
                setTextCursor(cursor);
                return true;
            }
        }
        if (closer.isNull()) return false;
        const bool roomAfter = next.isNull() || next.isSpace() ||
                               QString(")]},;:").contains(next);
        // An apostrophe inside a word is not the start of a string.
        const bool quote = typed == closer;
        if (!roomAfter || (quote && (before.isLetterOrNumber() || before == typed)))
            return false;
        cursor.insertText(QString(typed) + closer);
        cursor.movePosition(QTextCursor::Left);
        setTextCursor(cursor);
        return true;
    }

    bool indentKey(QKeyEvent *event) {
        QTextCursor cursor = textCursor();
        const int key = event->key();
        if (key == Qt::Key_Return || key == Qt::Key_Enter) {
            const QString line = cursor.block().text().left(cursor.positionInBlock());
            int spaces = 0;
            while (spaces < line.size() && line[spaces].isSpace()) ++spaces;
            const QString indent = line.left(spaces);
            const QString trimmed = line.trimmed();
            const bool opens =
                trimmed.endsWith('{') || trimmed.endsWith('(') ||
                trimmed.endsWith('[') || (lang == "py" && trimmed.endsWith(':'));
            const QChar next = charAt(cursor.selectionEnd());
            const bool between = opens && !next.isNull() &&
                                 next == closerFor(charAt(cursor.position() - 1));
            cursor.beginEditBlock();
            cursor.insertText("\n" + indent + QString(opens ? kIndent : 0, ' '));
            if (between) {  // put the closer on its own line
                const int middle = cursor.position();
                cursor.insertText("\n" + indent);
                cursor.setPosition(middle);
            }
            cursor.endEditBlock();
            setTextCursor(cursor);
            ensureCursorVisible();
            return true;
        }
        if (key != Qt::Key_Tab && key != Qt::Key_Backtab) return false;
        if (key == Qt::Key_Tab && !cursor.hasSelection()) {
            cursor.insertText(QString(kIndent - cursor.positionInBlock() % kIndent, ' '));
            setTextCursor(cursor);
            return true;
        }
        // Shift the selected lines right (Tab) or left (Shift+Tab).
        int first = document()->findBlock(cursor.selectionStart()).blockNumber();
        QTextBlock endBlock = document()->findBlock(cursor.selectionEnd());
        int last = endBlock.blockNumber();
        if (last > first && cursor.selectionEnd() == endBlock.position()) --last;
        cursor.beginEditBlock();
        for (int n = first; n <= last; ++n) {
            QTextCursor line(document()->findBlockByNumber(n));
            if (key == Qt::Key_Tab) {
                line.insertText(QString(kIndent, ' '));
            } else {
                for (int i = 0; i < kIndent && line.block().text().startsWith(' '); ++i)
                    line.deleteChar();
            }
        }
        cursor.endEditBlock();
        return true;
    }

    void suggest(const QString &typed) {
        QTextCursor cursor = textCursor();
        const QString line = cursor.block().text().left(cursor.positionInBlock());
        int start = line.size();
        while (start > 0 && (line[start - 1].isLetterOrNumber() || line[start - 1] == '_'))
            --start;
        const QString prefix = line.mid(start);
        const bool typing = typed.size() == 1 &&
                            (typed[0].isLetterOrNumber() || typed[0] == '_');
        if (!typing || prefix.size() < 2 || prefix[0].isDigit()) {
            completer->popup()->hide();
            return;
        }
        // Keywords, plus the words already used in this file.
        const QStringList keys = keywordsFor(lang);
        QSet<QString> all(keys.begin(), keys.end());
        static const QRegularExpression word("[A-Za-z_][A-Za-z0-9_]{2,}");
        const QString text = toPlainText();
        if (text.size() < 200000) {
            auto found = word.globalMatch(text);
            while (found.hasNext()) {
                const auto match = found.next();
                if (match.capturedEnd() != cursor.position()) all.insert(match.captured());
            }
        }
        QStringList matches;
        for (const QString &w : all)
            if (w.startsWith(prefix) && w != prefix) matches << w;
        // A complete word must leave Enter free to start a new line.
        if (matches.isEmpty() || all.contains(prefix)) {
            completer->popup()->hide();
            return;
        }
        matches.sort();
        model->setStringList(matches);
        completer->setCompletionPrefix(prefix);
        completer->popup()->setCurrentIndex(completer->completionModel()->index(0, 0));
        QRect box = cursorRect();
        box.translate(viewportMargins().left(), 0);
        box.setWidth(220);
        completer->complete(box);
    }

    // Highlights the bracket beside the cursor and its partner.
    void markBrackets() {
        QList<QTextEdit::ExtraSelection> marks;
        const QString text = lang.isEmpty() ? QString() : toPlainText();
        if (!text.isEmpty() && text.size() < 200000) {
            const QString opens = "([{", closes = ")]}";
            int at = textCursor().position() - 1;
            auto isBracket = [&](int i) {
                return i >= 0 && i < text.size() &&
                       (opens.contains(text[i]) || closes.contains(text[i]));
            };
            if (!isBracket(at)) ++at;
            if (isBracket(at)) {
                const bool forward = opens.contains(text[at]);
                const int kind = forward ? opens.indexOf(text[at]) : closes.indexOf(text[at]);
                int depth = 0;
                for (int i = at; i >= 0 && i < text.size(); i += forward ? 1 : -1) {
                    if (text[i] == opens[kind]) ++depth;
                    else if (text[i] == closes[kind]) --depth;
                    if (depth != 0) continue;
                    for (int position : {at, i}) {
                        QTextEdit::ExtraSelection mark;
                        mark.format.setBackground(QColor(124, 140, 255, 90));
                        mark.cursor = QTextCursor(document());
                        mark.cursor.setPosition(position);
                        mark.cursor.movePosition(QTextCursor::Right, QTextCursor::KeepAnchor);
                        marks << mark;
                    }
                    break;
                }
            }
        }
        setExtraSelections(marks);
    }
};
