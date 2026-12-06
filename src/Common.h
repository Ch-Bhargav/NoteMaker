#pragma once

// Qt headers and small helpers shared by the whole app.
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QColorDialog>
#include <QDate>
#include <QDialog>
#include <QFile>
#include <QFileDialog>
#include <QFontDatabase>
#include <QFontDialog>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMenuBar>
#include <QSet>
#include <QSettings>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPageSize>
#include <QPdfWriter>
#include <QPrintDialog>
#include <QPrinter>
#include <QProcess>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSaveFile>
#include <QShortcut>
#include <QSplitter>
#include <QTextEdit>
#include <QTextList>
#include <memory>
#include <QTimer>
#include <QToolButton>
#include <QStackedWidget>
#include <QTextBlock>
#include <QToolBar>
#include <QTreeWidget>
#include <QStandardPaths>
#include <QTabBar>
#include <QTableWidget>
#include <QVBoxLayout>
#include <stdexcept>
#include <vector>

inline QString str(const std::string &s) { return QString::fromStdString(s); }

// Adds a push button to a row.
inline QPushButton *button(const QString &text, QHBoxLayout *row) {
    auto *b = new QPushButton(text);
    b->setAutoDefault(false);
    row->addWidget(b);
    return b;
}
