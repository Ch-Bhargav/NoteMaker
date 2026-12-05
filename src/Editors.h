#pragma once

// The two editing widgets: plain/code text and rich notes.
#include "CodeAssist.h"
#include "Common.h"

// A plain text editor with line numbers in a left margin.
class CodeEditor : public SmartEditor {
public:
    CodeEditor() {
        setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
        gutter = new Gutter(this);
        connect(this, &QPlainTextEdit::blockCountChanged, this,
                [this](int) { updateMargin(); });
        connect(this, &QPlainTextEdit::updateRequest, this,
                [this](const QRect &, int) { gutter->update(); });
        updateMargin();
    }

protected:
    void resizeEvent(QResizeEvent *event) override {
        QPlainTextEdit::resizeEvent(event);
        placeGutter();
    }

    void changeEvent(QEvent *event) override {
        QPlainTextEdit::changeEvent(event);
        if (event->type() == QEvent::FontChange && gutter) updateMargin();
    }

private:
    struct Gutter : QWidget {
        explicit Gutter(CodeEditor *e) : QWidget(e), owner(e) {}
        void paintEvent(QPaintEvent *) override { owner->paintNumbers(); }
        CodeEditor *owner;
    };
    Gutter *gutter = nullptr;

    int gutterWidth() const {
        const int digits = QString::number(qMax(1, blockCount())).size();
        return 16 + fontMetrics().horizontalAdvance('9') * qMax(2, digits);
    }

    void updateMargin() {
        setViewportMargins(gutterWidth(), 0, 0, 0);
        placeGutter();
    }

    void placeGutter() {
        const QRect area = contentsRect();
        gutter->setGeometry(area.left(), area.top(), gutterWidth(),
                            viewport()->height());
    }

    // Draws a number beside each visible line.
    void paintNumbers() {
        QPainter painter(gutter);
        painter.setFont(font());
        painter.setPen(palette().color(QPalette::PlaceholderText));
        for (QTextBlock block = firstVisibleBlock(); block.isValid();
             block = block.next()) {
            const QRectF box =
                blockBoundingGeometry(block).translated(contentOffset());
            if (box.top() > gutter->height()) break;
            painter.drawText(QRectF(0, box.top(), gutter->width() - 8,
                                    fontMetrics().height()),
                             Qt::AlignRight,
                             QString::number(block.blockNumber() + 1));
        }
    }
};

// Editor for .note files, which keep formatting.
class RichEditor : public QTextEdit {
public:
    static constexpr int kBody = 14, kSubtitle = 18, kTitle = 26;

    RichEditor() {
        QFont base = QApplication::font();
        base.setPointSize(kBody);
        setFont(base);
    }

protected:
    // Pressing Enter at the end of a title or subtitle goes back to body text.
    void keyPressEvent(QKeyEvent *event) override {
        const bool leavingHeading =
            (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) &&
            textCursor().atBlockEnd() &&
            currentCharFormat().fontPointSize() >= kSubtitle;
        QTextEdit::keyPressEvent(event);
        if (leavingHeading) {
            QTextCharFormat body;
            body.setFontPointSize(kBody);
            body.setFontWeight(QFont::Normal);
            textCursor().setBlockCharFormat(body);
            setCurrentCharFormat(body);
        }
    }
};
