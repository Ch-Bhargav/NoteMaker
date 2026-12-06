# NoteMaker

A note maker and code editor for macOS, written in C++17 with Qt 6. It keeps a library of folders and notes, edits rich text and code, keeps a full save log for every note, and has optional per-folder version control. The look follows VS Code, in dark and light.

![NoteMaker editing a Python file with the terminal open](docs/screenshots/editor-dark.png)

## Contents

- [Build and run](#build-and-run)
- [Features](#features)
- [Screenshots](#screenshots)
- [Keyboard shortcuts](#keyboard-shortcuts)
- [How notes are stored](#how-notes-are-stored)
- [Code layout](#code-layout)
- [Roadmap](#roadmap)

## Build and run

```
brew install cmake qt
cmake -S . -B build -DCMAKE_PREFIX_PATH="$(brew --prefix qt)"
cmake --build build
open build/NoteMaker.app
```

Notes are stored in `~/Documents/NoteMakerLibrary`.

## Features

**Library**
- Folders, nested folders, and a Miscellaneous folder for notes that aren't in any folder
- Library home page as a list or a gallery (remembered between launches)
- Explorer sidebar on the left, shown while a note is open: click a note to open it, click a folder to expand it, right-click for New, Rename, Move and Trash
- Library search across all notes
- Rename, move and move to Trash, with history and versions kept together with the note

**Editing**
- Open, edit, save, undo, redo, find and replace
- Tabs: several notes open at once, unsaved marker on each tab
- Line numbers and word and character counts
- Auto-recovery: unsaved work in every tab is restored after a crash
- Templates (Bug Report, Daily Journal, Meeting Notes, To-Do List) that are ordinary notes you can edit
- Fonts: family and size, remembered between launches
- Formats: `.txt`, `.note` (rich text), `.md`, `.csv`, `.json`, `.xml`, `.yaml`, `.log`, `.html`, `.cpp`, `.h`, `.py`, `.java`, `.js`, `.sql`, `.sh`

![A rich text note with the formatting toolbar](docs/screenshots/rich-note.png)

**Rich text notes (`.note`)**
- Title, Subtitle and Body styles
- Bold, italic, underline
- Left, center, right and justified alignment
- Bullet lists

**Coding**
- Syntax colours, bracket and quote completion, and code suggestions
- Built-in terminal panel
- A green **Run** button appears in the top bar when the open file can be run, and runs it in the terminal (also Run > Run File)
- Export to PDF and print

**Save log and version control**
- Every save asks for the author. Each note keeps a log of date, time, author, and Created or Edited
- The save history also shows whether that save was committed
- Version control is optional and per folder, like `git init`: Version > Turn On Version Control, or right-click a folder
- Inside a turned-on folder (and the folders inside it) every save keeps a copy, so any save can be viewed or restored
- Version > Commit saves a named snapshot with a message. Version > Commits and Revert lists the commits, lets you view one, and reverts the note to it. Reverting puts the old text in the editor and writes nothing until you save
- Folders without version control keep the save log only

![Save history with the Committed column](docs/screenshots/history.png)

![Commits and Revert dialog](docs/screenshots/commits.png)

## Screenshots

Light theme (follows the macOS appearance setting):

![Light theme](docs/screenshots/editor-light.png)

Library as a list:

![Library list view](docs/screenshots/library-list.png)

Library as a gallery:

![Library gallery view](docs/screenshots/library-gallery.png)

## Keyboard shortcuts

Shortcuts use Cmd on macOS.

| Action | Shortcut |
|---|---|
| New note | Cmd+N |
| New folder | Cmd+Shift+N |
| New top-level folder | Cmd+Option+N |
| Save | Cmd+S |
| Close tab | Cmd+W |
| Next / previous tab | Ctrl+Option+Right / Left |
| Find and replace | Cmd+F |
| Search library | Cmd+Shift+F |
| Save history | Cmd+Shift+H |
| Commit | Cmd+K |
| Commits and Revert | Cmd+Shift+K |
| Run file | Cmd+R |
| Stop | Cmd+. |
| Show or hide terminal | Cmd+J |
| Show or hide sidebar | Cmd+B |
| Back / forward | Cmd+[ and Cmd+] |
| Library home | Cmd+Shift+L |
| List / gallery view | Cmd+1 / Cmd+2 |
| Font dialog | Cmd+T |
| Bigger / smaller / default font | Cmd+= / Cmd+- / Cmd+0 |
| Title / Subtitle / Body | Cmd+Option+1 / 2 / 0 |
| Export as PDF | Cmd+Option+P |
| Print | Cmd+P |
| Move to Trash | Cmd+Backspace |

## How notes are stored

Folders are ordinary folders and notes are ordinary files, so the library can be browsed in Finder.

| File | Purpose |
|---|---|
| `<note>` | The note itself. `.note` is rich text (HTML), everything else is plain text |
| `<note>.history` | Save log: date, time, author, action (tab separated) |
| `.versions-<note>/` | A copy of each save (only in folders with version control) |
| `<note>.commits` and `.commits-<note>/` | Commit log and snapshots (only in folders with version control) |
| `.vc` | Marker file that turns on version control for a folder and its subfolders |
| `.recovery` | Unsaved work, for auto-recovery |

Saves are written to a temporary file first and then swapped in, so a failed save keeps the old note.

## Code layout

Everything is in `src/`.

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
| `Versioning.cpp` | Turn on version control, commit, revert |
| `Formatting.cpp` | Rich text and fonts |
| `Tools.cpp` | Templates, terminal and Run File, PDF and printing |
| `Editors.h`, `CodeAssist.h` | Text editing widgets and programming help |
| `TerminalPanel.h` | The command panel |
| `Theme.h` / `.cpp` | Colours, styles and icons |
| `NoteStore.h` / `.cpp` | Storage on disk (plain C++, no Qt) |

`NoteStore` has no Qt code, so the storage layer can be reused or tested on its own.

## Roadmap

- Settings window
- Pinned and recent notes
- App icon and installer
- Plugins (script plugins in a `plugins` folder first)
- AI features, last
