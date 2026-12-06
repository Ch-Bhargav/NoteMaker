#include "Theme.h"

#include "Common.h"

// Follows the macOS light or dark setting at launch.
void applyTheme(QApplication &app, bool dark) {
    const QColor window(dark ? "#1e1e22" : "#f5f5f7");
    const QColor surface(dark ? "#28282d" : "#ffffff");
    const QColor text(dark ? "#ececf1" : "#1d1d1f");
    const QColor muted(dark ? "#8e8e99" : "#86868b");
    const QColor line(dark ? "#3a3a42" : "#e2e2e7");
    const QColor hover(dark ? "#34343b" : "#ebebf0");
    const QColor accent(dark ? "#7c8cff" : "#4f5bd5");
    const QColor selected(dark ? "#3b4070" : "#dfe2ff");

    app.setStyle("Fusion");
    QPalette p;
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, surface);
    p.setColor(QPalette::AlternateBase, window);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, surface);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::PlaceholderText, muted);
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, Qt::white);
    p.setColor(QPalette::ToolTipBase, surface);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, muted);
    p.setColor(QPalette::Disabled, QPalette::WindowText, muted);
    app.setPalette(p);

    QString css = R"(
        QToolBar { background: @surface; border: 1px solid @line;
                   border-radius: 10px; padding: 4px; spacing: 2px; }
        QToolBar::separator { background: @line; width: 1px; margin: 5px 6px; }
        QToolButton { border: none; border-radius: 6px; padding: 5px 11px;
                      color: @text; background: transparent; }
        QToolButton:hover { background: @hover; }
        QToolButton:pressed { background: @selected; }
        QToolButton:disabled { color: @muted; background: transparent; }
        QToolButton::menu-indicator { image: none; width: 0; }
        QLabel#heading { font-size: 22px; font-weight: 600; padding: 6px 2px; }
        QLabel#status { color: @muted; font-size: 12px; padding: 0 4px; }
        QTreeWidget, QListWidget, QPlainTextEdit, QTextEdit {
            background: @surface; border: 1px solid @line;
            border-radius: 10px; padding: 6px; outline: 0; }
        QTreeView::item { padding: 6px 2px; }
        QTreeView::item:hover, QListView::item:hover { background: @hover; }
        QTreeView::item:selected, QListView::item:selected {
            background: @selected; color: @text; }
        QListView::item { border-radius: 8px; padding: 8px; }
        QHeaderView::section { background: @surface; color: @muted;
            border: none; border-bottom: 1px solid @line; padding: 6px; }
        QLineEdit, QComboBox { background: @surface; border: 1px solid @line;
            border-radius: 6px; padding: 6px 8px; }
        QLineEdit:focus, QComboBox:focus { border: 1px solid @accent; }
        QPushButton { background: @surface; border: 1px solid @line;
            border-radius: 6px; padding: 6px 14px; }
        QPushButton:hover { background: @hover; }
        QPushButton:default { background: @accent; color: white;
            border: 1px solid @accent; }
        QTabBar::tab { background: transparent; border: 1px solid @line;
            border-radius: 8px; padding: 5px 12px; margin: 0 4px 4px 0;
            color: @muted; }
        QTabBar::tab:selected { background: @surface; color: @text; }
        QTabBar::tab:hover:!selected { background: @hover; }
        QToolButton#tabClose { padding: 0 5px; border-radius: 4px;
            color: @muted; font-size: 16px; }
        QToolButton#tabClose:hover { background: @hover; color: @text; }
    )";
    const std::pair<const char *, QColor> names[] = {
        {"@surface", surface}, {"@selected", selected}, {"@accent", accent},
        {"@hover", hover}, {"@muted", muted}, {"@line", line}, {"@text", text}};
    for (const auto &n : names) css.replace(n.first, n.second.name());
    app.setStyleSheet(css);
}

// Icons are drawn here, so the app needs no image files.
QIcon drawIcon(bool isFolder) {
    QPixmap image(128, 128);
    image.fill(Qt::transparent);
    QPainter p(&image);
    p.setRenderHint(QPainter::Antialiasing);
    p.setPen(Qt::NoPen);
    if (isFolder) {
        p.setBrush(QColor("#5a67d8"));
        p.drawRoundedRect(QRectF(10, 22, 52, 36), 9, 9);
        p.drawRoundedRect(QRectF(10, 34, 108, 74), 11, 11);
        p.setBrush(QColor("#8b98ff"));
        p.drawRoundedRect(QRectF(10, 46, 108, 62), 11, 11);
    } else {
        p.setPen(QPen(QColor("#b9bac6"), 3));
        p.setBrush(QColor("#fbfbfd"));
        p.drawRoundedRect(QRectF(26, 12, 76, 104), 10, 10);
        p.setPen(QPen(QColor("#8b98ff"), 6, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(42, 40, 72, 40);
        p.setPen(QPen(QColor("#c4c5d0"), 5, Qt::SolidLine, Qt::RoundCap));
        for (int y : {58, 74, 90}) p.drawLine(42, y, 86, y);
    }
    p.end();
    return QIcon(image);
}
