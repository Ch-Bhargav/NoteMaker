# NoteMaker

**A native macOS note-taking and code editing application built with C++17 and Qt 6.**

NoteMaker is a desktop application designed to bring note management, text editing, version history, and lightweight development tools into a single workspace.

It combines a structured library system with a multi-tab editor, automatic recovery, file versioning, rich-text formatting, and an integrated terminal. Notes are stored locally, with a dedicated storage layer implemented using standard C++ and `std::filesystem`.

---

## Overview

NoteMaker provides a unified environment for writing, organizing, editing, and managing files.

Rather than treating notes as isolated documents, it organizes them into a navigable library with support for nested folders, multiple open documents, historical versions, and recovery of unsaved work.

The application also includes programming-oriented features such as syntax-aware editing assistance, code completion, and the ability to execute files directly from the integrated terminal.

## Features

### 📚 Library and File Management

- Organized library with support for nested folders.
- Dedicated Miscellaneous folder for unorganized notes.
- List and gallery views with persistent view preferences.
- Create, rename, move, and trash notes and folders.
- Library-wide search.
- VS Code-style explorer sidebar with expandable folder trees.
- Context menus for common file operations.
- Navigation between previously visited locations.

### 📝 Editor

- Multi-tab editing environment.
- Open, edit, save, undo, and redo.
- Individual tab close controls and unsaved-change indicators.
- Automatic tab switching when reopening an already-open document.
- Find and replace.
- Line numbering.
- Word and character counting.
- Keyboard shortcuts for common editing operations.

**Supported file formats:**

`.txt` `.note` `.md` `.csv` `.json` `.xml` `.yaml` `.log` `.html` `.cpp` `.h` `.py` `.java` `.js` `.sql` `.sh`

### 🕒 Version History and Recovery

NoteMaker maintains a history of saved changes for individual notes.

- Author identification when saving.
- Save records containing date, time, author, and operation type.
- Distinction between Created and Edited operations.
- Individual copies of saved versions.
- Complete history table for each note.
- View previous versions.
- Restore earlier versions.
- Automatic recovery of unsaved work across open tabs after a crash.

### ✍️ Rich Text Editing

The `.note` format supports structured document formatting.

- Title, subtitle, and body styles.
- Bold, italic, and underline.
- Left, center, right, and justified alignment.
- Bullet lists.
- Conversion of plain-text notes into rich-text documents.

### 💻 Development Tools

NoteMaker includes a collection of tools for lightweight programming workflows.

- Bracket and quotation completion.
- Programming assistance.
- Code completion suggestions.
- Integrated terminal panel.
- Run File functionality to execute the currently open file through the terminal.

### 🎨 Customization and Appearance

- Custom application theme.
- Consistent color palette and styled interface components.
- Rounded panels, toolbars, and editor tabs.
- Font family and size selection.
- Persistent font preferences.
- Customizable workspace navigation.

### 📄 Export and Printing

- Export notes to PDF.
- Print documents.

---

## Application Interface

The interface is organized around a central workspace with dedicated navigation, library, editor, and terminal areas.

- **Navigation Bar:** Access Library, Search, Terminal, Sidebar, and navigation controls.
- **Library:** Browse folders and notes using list or gallery layouts.
- **Editor:** Work with multiple documents through tabs.
- **Sidebar:** Navigate the complete library hierarchy.
- **Terminal:** Execute commands and run supported files without leaving the application.

---

## Technical Architecture

NoteMaker is developed using C++17 and Qt 6.

One of its architectural decisions is the separation of file storage from the graphical application layer.

The storage implementation uses standard C++ and `std::filesystem`, keeping core file operations independent of Qt.

### Technology Stack

| Component | Technology |
|---|---|
| Programming Language | C++17 |
| GUI Framework | Qt 6 |
| Build System | CMake |
| File Management | C++ Standard Library |
| Filesystem Operations | `std::filesystem` |
| Platform | macOS |

### Project Structure

The source code is organized into separate components according to application responsibilities.

| File | Responsibility |
|---|---|
| `main.cpp` | Application entry point |
| `MainWindow.h/.cpp` | Main window and application setup |
| `Menus.cpp` | Menu bar and context menus |
| `Library.cpp` | Library views, navigation, notes, and folders |
| `Sidebar.cpp` | Library explorer sidebar |
| `FileActions.cpp` | Rename, move, trash, and search operations |
| `EditorPage.cpp` | Editor tabs, document operations, and find/replace |
| `History.cpp` | Save history, version management, and recovery |
| `Formatting.cpp` | Rich-text formatting and font management |
| `Tools.cpp` | Templates, terminal, file execution, PDF export, and printing |
| `Editors.h` | Text editing widgets |
| `CodeAssist.h` | Programming assistance |
| `TerminalPanel.h` | Integrated terminal interface |
| `Theme.h/.cpp` | Application styling, colors, and icons |
| `NoteStore.h/.cpp` | Filesystem storage implementation |

---

## Storage

Notes are stored locally on the user's machine.

**Default library location:**

```text
~/Documents/NoteMakerLibrary/
```

The storage layer uses filesystem operations to manage notes and folders.

Some important storage characteristics:

- Notes are maintained as files on disk.
- Folder hierarchies are represented through the filesystem.
- Saves use a temporary-file approach before replacing the existing file.
- Failed saves preserve the previous version of the note.
- File and folder names are validated to prevent invalid or unsafe paths.
- Version history is maintained alongside individual notes.
- Moving and renaming notes also preserves their associated history.

No cloud account is required for the current local-storage workflow.

---

## Installation and Build

### Prerequisites

- macOS
- Homebrew
- CMake
- Qt 6
- C++17-compatible compiler

### 1. Install dependencies

```bash
brew install cmake qt
```

### 2. Clone the repository

```bash
git clone <repository-url>
cd NoteMaker
```

### 3. Configure the project

```bash
cmake -S . -B build \
  -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
```

### 4. Build

```bash
cmake --build build
```

### 5. Run

```bash
open build/NoteMaker.app
```

---

## Development Status

**Current status: Active development**

The core application features have been implemented, including library management, multi-tab editing, local storage, version history, automatic recovery, rich-text formatting, and integrated development tools.

The application is still undergoing development and testing.

### Known Limitations

- PDF export has not yet been confirmed working on macOS.
- The application has been tested in a headless Linux environment but has not yet undergone direct testing by the developer on macOS.

---

## Roadmap

The following features are planned for future development.

| Feature | Status |
|---|---|
| Core note management | Implemented |
| Multi-tab editor | Implemented |
| Local filesystem storage | Implemented |
| Save history and version restoration | Implemented |
| Automatic recovery | Implemented |
| Rich-text formatting | Implemented |
| Integrated terminal | Implemented |
| Code assistance | Implemented |
| PDF export and printing | Implemented, testing pending |
| Settings window | Planned |
| Pinned and recent notes | Planned |
| Application icon | Planned |
| macOS installer and packaging | Planned |
| Script-based plugin system | Planned |
| Cloud-based AI features | Future consideration |

---

## Project Philosophy

NoteMaker is being developed around a simple idea:

**Writing, organizing, and working with files should happen in one uninterrupted workspace.**

The goal is to build a practical desktop environment that combines the simplicity of a note-taking application with selected capabilities of a code editor, while keeping the underlying storage local, transparent, and independent of the graphical interface.

The project is actively evolving, with an emphasis on modular architecture, reliable file operations, and a clean user experience.

---

*Built with C++17 and Qt 6.*
