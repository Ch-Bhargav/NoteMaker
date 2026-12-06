#include "NoteStore.h"

#include <algorithm>
#include <cctype>
#include <ctime>
#include <fstream>
#include <iterator>
#include <sstream>
#include <stdexcept>

namespace fs = std::filesystem;

namespace {

// Rejects names that could escape the library folder or be hidden.
void checkName(const std::string &name) {
    if (name.empty() || name[0] == '.' ||
        name.find_first_of("/\\:") != std::string::npos) {
        throw std::invalid_argument("Invalid name: " + name);
    }
}

std::string now(const char *format) {
    std::time_t t = std::time(nullptr);
    std::tm local{};
    localtime_r(&t, &local);
    char buffer[32];
    std::strftime(buffer, sizeof buffer, format, &local);
    return buffer;
}

std::string lower(std::string s) {
    for (char &c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool taken(const fs::path &from, const fs::path &to) {
    // On macOS "a" and "A" are one file, so a change of case is allowed.
    return fs::exists(to) && !fs::equivalent(from, to);
}

// Hidden folder beside a note that holds a copy of each saved version.
fs::path versionsOf(const fs::path &note) {
    return note.parent_path() /
           fs::u8path(".versions-" + note.filename().u8string());
}

// Hidden folder and log beside a note that hold its commits.
fs::path commitsOf(const fs::path &note) {
    return note.parent_path() /
           fs::u8path(".commits-" + note.filename().u8string());
}

fs::path commitLogOf(const fs::path &note) {
    fs::path log = note;
    log += ".commits";
    return log;
}

std::string oneLine(std::string s) {
    for (char &c : s) {
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    }
    return s;
}

// Moves a note file, its history and its versions together.
void relocate(const fs::path &from, const fs::path &to) {
    fs::path oldLog = from, newLog = to;
    oldLog += ".history";
    newLog += ".history";
    if (!fs::exists(from)) throw std::runtime_error("The note no longer exists.");
    const bool hasLog = fs::exists(oldLog);
    const fs::path oldCopies = versionsOf(from), newCopies = versionsOf(to);
    const bool hasCopies = fs::exists(oldCopies);
    const fs::path oldCommitLog = commitLogOf(from), newCommitLog = commitLogOf(to);
    const fs::path oldCommits = commitsOf(from), newCommits = commitsOf(to);
    const bool hasCommitLog = fs::exists(oldCommitLog);
    const bool hasCommits = fs::exists(oldCommits);
    if (taken(from, to) || (hasLog && taken(oldLog, newLog)) ||
        (hasCopies && taken(oldCopies, newCopies)) ||
        (hasCommitLog && taken(oldCommitLog, newCommitLog)) ||
        (hasCommits && taken(oldCommits, newCommits))) {
        throw std::runtime_error("A note with that name already exists there.");
    }
    fs::rename(from, to);
    if (hasLog) fs::rename(oldLog, newLog);
    if (hasCopies) fs::rename(oldCopies, newCopies);
    if (hasCommitLog) fs::rename(oldCommitLog, newCommitLog);
    if (hasCommits) fs::rename(oldCommits, newCommits);
}

}  // namespace

fs::path NoteStore::pathOf(const std::string &folder,
                           const std::string &note) const {
    return note.empty() ? folderPath(folder) : notePath(folder, note);
}

void NoteStore::renameNote(const std::string &folder, const std::string &note,
                           const std::string &newName) {
    checkName(newName);
    const fs::path from = notePath(folder, note);
    fs::path to = from.parent_path() / fs::u8path(newName);
    to += from.extension();
    relocate(from, to);
}

void NoteStore::moveNote(const std::string &folder, const std::string &note,
                         const std::string &newFolder) {
    const fs::path from = notePath(folder, note);
    const fs::path target = folderPath(newFolder);
    if (!fs::is_directory(target))
        throw std::runtime_error("That folder no longer exists.");
    relocate(from, target / from.filename());
}

void NoteStore::renameFolder(const std::string &folder,
                             const std::string &newName) {
    checkName(newName);
    if (folder == kMisc) throw std::runtime_error("Miscellaneous cannot change.");
    const fs::path from = folderPath(folder);
    const fs::path to = from.parent_path() / fs::u8path(newName);
    if (taken(from, to))
        throw std::runtime_error("That name is already used there.");
    fs::rename(from, to);
}

void NoteStore::moveFolder(const std::string &folder,
                           const std::string &newParent) {
    if (folder == kMisc) throw std::runtime_error("Miscellaneous cannot change.");
    if (newParent == folder || newParent.rfind(folder + "/", 0) == 0)
        throw std::runtime_error("A folder cannot move into itself.");
    const fs::path from = folderPath(folder);
    const fs::path target = newParent.empty() ? root_ : folderPath(newParent);
    if (!fs::is_directory(target))
        throw std::runtime_error("That folder no longer exists.");
    if (fs::exists(target / from.filename()))
        throw std::runtime_error("That name is already used there.");
    fs::rename(from, target / from.filename());
}

const std::vector<std::string> &NoteStore::formats() {
    static const std::vector<std::string> list = {
        ".txt", ".note", ".md",  ".csv", ".json", ".xml", ".yaml", ".log", ".html",
        ".cpp", ".h",   ".py",  ".java", ".js",  ".sql", ".sh"};
    return list;
}

bool NoteStore::hasFormat(const std::string &name) {
    const std::string ext =
        lower(fs::u8path(name).extension().u8string());
    const auto &list = formats();
    return std::find(list.begin(), list.end(), ext) != list.end();
}

bool NoteStore::exists(const std::string &folder,
                       const std::string &note) const {
    return fs::exists(notePath(folder, note));
}

NoteStore::NoteStore(fs::path root) : root_(std::move(root)) {
    fs::create_directories(root_ / kMisc);
}

fs::path NoteStore::folderPath(const std::string &folder) const {
    if (folder.empty()) return root_ / kMisc;
    // Check every level, so no part can escape the library.
    fs::path path = root_;
    std::size_t start = 0;
    while (true) {
        const std::size_t slash = folder.find('/', start);
        const std::string part = folder.substr(
            start, slash == std::string::npos ? slash : slash - start);
        checkName(part);
        path /= fs::u8path(part);
        if (slash == std::string::npos) return path;
        start = slash + 1;
    }
}

fs::path NoteStore::notePath(const std::string &folder,
                             const std::string &note) const {
    checkName(note);
    return folderPath(folder) /
           fs::u8path(hasFormat(note) ? note : note + ".txt");
}

void NoteStore::createFolder(const std::string &folder) {
    if (folder.empty()) throw std::invalid_argument("Folder name is empty");
    fs::create_directories(folderPath(folder));
}

std::vector<std::string> NoteStore::folders(const std::string &parent) const {
    std::vector<std::string> result;
    const fs::path base = parent.empty() ? root_ : folderPath(parent);
    for (const auto &entry : fs::directory_iterator(base)) {
        std::string name = entry.path().filename().u8string();
        if (entry.is_directory() && !entry.is_symlink() && name[0] != '.') result.push_back(name);
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::string> NoteStore::notes(const std::string &folder) const {
    std::vector<std::string> result;
    for (const auto &entry : fs::directory_iterator(folderPath(folder))) {
        const fs::path &p = entry.path();
        const std::string file = p.filename().u8string();
        if (entry.is_regular_file() && file[0] != '.' && hasFormat(file)) {
            // Hide ".txt", unless the rest would look like another format.
            const std::string stem = p.stem().u8string();
            const bool hide = p.extension() == ".txt" && !hasFormat(stem);
            result.push_back(hide ? stem : file);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

void NoteStore::save(const std::string &folder, const std::string &note,
                     const std::string &text, const std::string &editor) {
    const fs::path path = notePath(folder, note);
    fs::create_directories(path.parent_path());

    // Check before writing: afterwards the file always exists.
    const char *action = fs::exists(path) ? "Edited" : "Created";

    // Write to a temporary file first, so a failed save keeps the old note.
    fs::path temp = path;
    temp += ".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        out << text;
        out.close();
        if (!out) throw std::runtime_error("Could not write note: " + note);
    }
    fs::rename(temp, path);

    // Keep a copy of this version, numbered to match its history entry.
    // Only folders under version control do this.
    if (isVersioned(folder)) {
        const fs::path copies = versionsOf(path);
        fs::create_directories(copies);
        std::ofstream copy(copies / std::to_string(history(folder, note).size()),
                           std::ios::binary | std::ios::trunc);
        copy << text;
        copy.close();
        if (!copy)
            throw std::runtime_error("Note saved, but its version copy failed: " + note);
    }

    std::string cleanEditor = editor;
    for (char &c : cleanEditor) {
        if (c == '\t' || c == '\n' || c == '\r') c = ' ';
    }

    fs::path historyPath = path;
    historyPath += ".history";
    std::ofstream log(historyPath, std::ios::app);
    log << now("%Y-%m-%d") << '\t' << now("%H:%M:%S") << '\t' << cleanEditor
        << '\t' << action << '\n';
    log.close();
    if (!log) throw std::runtime_error("Note saved, but history failed: " + note);
}

std::string NoteStore::load(const std::string &folder,
                            const std::string &note) const {
    std::ifstream in(notePath(folder, note), std::ios::binary);
    if (!in) throw std::runtime_error("Could not open note: " + note);
    return std::string(std::istreambuf_iterator<char>(in), {});
}

fs::path NoteStore::versionsPath(const std::string &folder,
                                 const std::string &note) const {
    return versionsOf(notePath(folder, note));
}

bool NoteStore::hasVersion(const std::string &folder, const std::string &note,
                           std::size_t index) const {
    return fs::exists(versionsPath(folder, note) / std::to_string(index));
}

std::string NoteStore::loadVersion(const std::string &folder,
                                   const std::string &note,
                                   std::size_t index) const {
    std::ifstream in(versionsPath(folder, note) / std::to_string(index),
                     std::ios::binary);
    if (!in) throw std::runtime_error("That version is not available.");
    return std::string(std::istreambuf_iterator<char>(in), {});
}

std::vector<HistoryEntry> NoteStore::history(const std::string &folder,
                                             const std::string &note) const {
    fs::path path = notePath(folder, note);
    path += ".history";

    std::vector<HistoryEntry> result;
    std::ifstream in(path);
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream fields(line);
        HistoryEntry e;
        if (std::getline(fields, e.date, '\t') &&
            std::getline(fields, e.time, '\t')) {
            std::getline(fields, e.editor, '\t');
            // Older entries have no action: the first one was the creation.
            if (!std::getline(fields, e.action))
                e.action = result.empty() ? "Created" : "Edited";
            result.push_back(e);
        }
    }
    return result;
}

bool NoteStore::isVersioned(const std::string &folder) const {
    // The folder itself, or any folder above it, carries the marker.
    std::string path = folder.empty() ? std::string(kMisc) : folder;
    while (true) {
        if (fs::exists(folderPath(path) / ".vc")) return true;
        const std::size_t slash = path.rfind('/');
        if (slash == std::string::npos) return false;
        path.resize(slash);
    }
}

void NoteStore::initVersioning(const std::string &folder) {
    const fs::path marker = folderPath(folder) / ".vc";
    if (isVersioned(folder))
        throw std::runtime_error("This folder already has version control.");
    std::ofstream out(marker);
    out << "NoteMaker version control\n";
    out.close();
    if (!out) throw std::runtime_error("Could not turn on version control.");
}

fs::path NoteStore::commitsPath(const std::string &folder,
                                const std::string &note) const {
    return commitsOf(notePath(folder, note));
}

fs::path NoteStore::commitsLogPath(const std::string &folder,
                                   const std::string &note) const {
    return commitLogOf(notePath(folder, note));
}

std::size_t NoteStore::commit(const std::string &folder, const std::string &note,
                              const std::string &message,
                              const std::string &editor) {
    if (!isVersioned(folder))
        throw std::runtime_error("This folder does not have version control.");
    const fs::path path = notePath(folder, note);
    if (!fs::exists(path)) throw std::runtime_error("Save the note before committing.");
    const std::size_t index = commits(folder, note).size();

    const fs::path dir = commitsOf(path);
    fs::create_directories(dir);
    std::ofstream copy(dir / std::to_string(index), std::ios::binary | std::ios::trunc);
    copy << load(folder, note);
    copy.close();
    if (!copy) throw std::runtime_error("Could not write the commit: " + note);

    // Remember which save this commit snapshots, so the save history can show it.
    const long savedAs = static_cast<long>(history(folder, note).size()) - 1;
    std::ofstream log(commitLogOf(path), std::ios::app);
    log << now("%Y-%m-%d") << '\t' << now("%H:%M:%S") << '\t' << oneLine(editor)
        << '\t' << oneLine(message) << '\t' << savedAs << '\n';
    log.close();
    if (!log) throw std::runtime_error("Could not log the commit: " + note);
    return index;
}

std::vector<CommitEntry> NoteStore::commits(const std::string &folder,
                                            const std::string &note) const {
    std::vector<CommitEntry> result;
    std::ifstream in(commitLogOf(notePath(folder, note)));
    std::string line;
    while (std::getline(in, line)) {
        std::istringstream fields(line);
        CommitEntry e;
        if (std::getline(fields, e.date, '\t') && std::getline(fields, e.time, '\t') &&
            std::getline(fields, e.editor, '\t')) {
            std::getline(fields, e.message, '\t');
            std::string saved;
            if (std::getline(fields, saved) && !saved.empty()) {
                try { e.save = std::stol(saved); } catch (...) {}
            }
            result.push_back(e);
        }
    }
    return result;
}

std::string NoteStore::loadCommit(const std::string &folder, const std::string &note,
                                  std::size_t index) const {
    std::ifstream in(commitsOf(notePath(folder, note)) / std::to_string(index),
                     std::ios::binary);
    if (!in) throw std::runtime_error("That commit is not available.");
    return std::string(std::istreambuf_iterator<char>(in), {});
}
