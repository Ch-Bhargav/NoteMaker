# NoteMaker

A note and code editor for macOS, written in C++17 with Qt 6.

## Build and run

    brew install cmake qt
    cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
    cmake --build build
    open build/NoteMaker.app

Notes are stored in `~/Documents/NoteMakerLibrary`.

## Code layout (`src/`)

| File | Contents |
|---|---|
| `main.cpp` | Starts the app |
| `MainWindow.h` / `.cpp` | The window class and its setup |
| `Menus.cpp` | Menu bar and right-click menu |
| `Library.cpp` | List and gallery views, navigation, new notes and folders |
| `Sidebar.cpp` | The explorer sidebar on the left |
| `FileActions.cpp` | Rename, move, trash, library search |
| `EditorPage.cpp` | Tabs, open, save, find and replace |
| `History.cpp` | Save history, versions, auto-recovery |
| `Formatting.cpp` | Rich text and fonts |
| `Tools.cpp` | Templates, terminal and Run File, PDF and printing |
| `Editors.h`, `CodeAssist.h` | Text editing widgets and programming help |
| `TerminalPanel.h` | The command panel |
| `Theme.h` / `.cpp` | Colours, styles and icons |
| `NoteStore.h` / `.cpp` | Storage on disk (plain C++, no Qt) |

## Version control (optional, per folder)
Version > Turn On Version Control (or right-click a folder) works like `git init`.
Inside such a folder every save keeps a copy, and Version > Commit (Cmd+K) saves a named
snapshot. Version > Commits and Revert (Cmd+Shift+K) lists commits and reverts to one.
Every note keeps its edit log (author, date, time) whether or not version control is on.
