#include "Theme.h"

#include "Common.h"

// Follows the macOS light or dark setting at launch.
void applyTheme(QApplication &app, bool dark) {
    // VS Code look: flat panes that touch, thin dividers, a blue accent.
    const QColor window(dark ? "#1e1e1e" : "#ffffff");       // editor background
    const QColor surface(dark ? "#1e1e1e" : "#ffffff");
    const QColor side(dark ? "#252526" : "#f3f3f3");         // sidebar, tab strip
    const QColor bar(dark ? "#333333" : "#dddddd");          // top button bar
    const QColor tab(dark ? "#2d2d2d" : "#ececec");          // inactive tab
    const QColor text(dark ? "#cccccc" : "#3b3b3b");
    const QColor muted(dark ? "#858585" : "#7a7a7a");
    const QColor line(dark ? "#3c3c3c" : "#d4d4d4");
    const QColor hover(dark ? "#2a2d2e" : "#e8e8e8");
    const QColor accent(dark ? "#007acc" : "#005fb8");
    const QColor selected(dark ? "#37373d" : "#e4e6f1");
    const QColor onAccent("#ffffff");
    const QColor green(dark ? "#89d185" : "#388a34");

    app.setStyle("Fusion");
    QPalette p;
    p.setColor(QPalette::Window, window);
    p.setColor(QPalette::WindowText, text);
    p.setColor(QPalette::Base, surface);
    p.setColor(QPalette::AlternateBase, side);
    p.setColor(QPalette::Text, text);
    p.setColor(QPalette::Button, surface);
    p.setColor(QPalette::ButtonText, text);
    p.setColor(QPalette::PlaceholderText, muted);
    p.setColor(QPalette::Highlight, accent);
    p.setColor(QPalette::HighlightedText, onAccent);
    p.setColor(QPalette::ToolTipBase, surface);
    p.setColor(QPalette::ToolTipText, text);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, muted);
    p.setColor(QPalette::Disabled, QPalette::WindowText, muted);
    app.setPalette(p);

    QString css = R"(
        QToolBar { background: @bar; border: none; border-bottom: 1px solid @line;
                   border-radius: 0; padding: 3px 6px; spacing: 2px; }
        QToolBar::separator { background: @line; width: 1px; margin: 5px 6px; }
        QToolButton { border: none; border-radius: 0; padding: 4px 11px;
                      color: @text; background: transparent; }
        QToolButton:hover { background: @hover; }
        QToolButton#runButton { color: @green; font-weight: 600; }
        QToolButton:pressed { background: @selected; }
        QToolButton:disabled { color: @muted; background: transparent; }
        QToolButton::menu-indicator { image: none; width: 0; }
        QSplitter::handle { background: @line; }
        QSplitter::handle:hover { background: @accent; }
        QLabel#heading { font-size: 15px; font-weight: 600; padding: 8px 12px; }
        QLabel#status { color: @muted; font-size: 12px; padding: 3px 12px; }
        QLabel#paneTitle { color: @muted; font-size: 11px; font-weight: 600;
                           padding: 9px 14px; background: @side; }
        QTreeWidget, QListWidget, QPlainTextEdit, QTextEdit {
            background: @surface; border: none; border-radius: 0;
            padding: 4px; outline: 0;
            selection-background-color: @accent; selection-color: @onAccent; }
        QTreeWidget#sidebar { background: @side; padding: 0 0 4px 0; }
        QTreeView::item { padding: 3px 2px; border-radius: 0; }
        QTreeView::item:hover, QListView::item:hover { background: @hover; }
        QTreeView::item:selected, QListView::item:selected {
            background: @selected; color: @text; }
        QListView::item { border-radius: 0; padding: 8px; }
        QHeaderView::section { background: @surface; color: @muted;
            border: none; border-bottom: 1px solid @line; padding: 6px; }
        QLineEdit, QComboBox { background: @tab; border: 1px solid @line;
            border-radius: 0; padding: 4px 8px; }
        QLineEdit:focus, QComboBox:focus { border: 1px solid @accent; }
        QPushButton { background: @tab; border: 1px solid @line;
            border-radius: 0; padding: 4px 14px; }
        QPushButton:hover { background: @hover; }
        QPushButton:default { background: @accent; color: @onAccent;
            border: 1px solid @accent; }
        QTabBar { background: @side; }
        QTabBar::tab { background: @tab; border: none; border-right: 1px solid @side;
            border-top: 1px solid transparent; border-radius: 0;
            padding: 7px 14px; margin: 0; color: @muted; }
        QTabBar::tab:selected { background: @surface; color: @text;
            border-top: 1px solid @accent; }
        QTabBar::tab:hover:!selected { background: @hover; }
        QToolButton#tabClose { padding: 0 5px; border-radius: 0;
            color: @muted; font-size: 16px; }
        QToolButton#tabClose:hover { background: @selected; color: @text; }
        QScrollBar:vertical { background: transparent; width: 12px; margin: 0; }
        QScrollBar::handle:vertical { background: @line; border-radius: 0;
            min-height: 24px; margin: 0 2px; }
        QScrollBar:horizontal { background: transparent; height: 12px; margin: 0; }
        QScrollBar::handle:horizontal { background: @line; border-radius: 0;
            min-width: 24px; margin: 2px 0; }
        QScrollBar::add-line, QScrollBar::sub-line { width: 0; height: 0; }
        QScrollBar::add-page, QScrollBar::sub-page { background: transparent; }
    )";
    const std::pair<const char *, QColor> names[] = {
        {"@surface", surface}, {"@selected", selected}, {"@accent", accent},
        {"@hover", hover}, {"@muted", muted}, {"@line", line}, {"@text", text},
        {"@onAccent", onAccent}, {"@green", green}, {"@side", side}, {"@bar", bar},
        {"@tab", tab}};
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
        p.setBrush(QColor("#6c8fd9"));
        p.drawRect(QRectF(10, 22, 52, 36));
        p.drawRect(QRectF(10, 34, 108, 74));
        p.setBrush(QColor("#89b4fa"));
        p.drawRect(QRectF(10, 46, 108, 62));
    } else {
        p.setPen(QPen(QColor("#b9bac6"), 3));
        p.setBrush(QColor("#fbfbfd"));
        p.drawRect(QRectF(26, 12, 76, 104));
        p.setPen(QPen(QColor("#8b98ff"), 6, Qt::SolidLine, Qt::RoundCap));
        p.drawLine(42, 40, 72, 40);
        p.setPen(QPen(QColor("#c4c5d0"), 5, Qt::SolidLine, Qt::RoundCap));
        for (int y : {58, 74, 90}) p.drawLine(42, y, 86, y);
    }
    p.end();
    return QIcon(image);
}
