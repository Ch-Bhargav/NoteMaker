#pragma once

#include <filesystem>
#include <string>
#include <vector>

struct HistoryEntry {
    std::string date;    // YYYY-MM-DD
    std::string time;    // HH:MM:SS
    std::string editor;
    std::string action;  // "Created" or "Edited"
};

struct CommitEntry {
    std::string date;     // YYYY-MM-DD
    std::string time;     // HH:MM:SS
    std::string editor;
    std::string message;
    long save = -1;       // position of the save it was made from in history(), or -1
};

// Folders are directories, notes are text files, and each note has a
// <file>.history file beside it. Errors are thrown as exceptions.
// A note name without a supported extension means a .txt file.
// Folders can be nested: "Work/Projects" is Projects inside Work.
class NoteStore {
public:
    static constexpr const char *kMisc = "Miscellaneous";

    explicit NoteStore(std::filesystem::path root);

    // Supported extensions, with the dot. The first one is the default.
    static const std::vector<std::string> &formats();
    static bool hasFormat(const std::string &name);
    bool exists(const std::string &folder, const std::string &note) const;

    void createFolder(const std::string &folder);
    // Direct subfolder names. An empty parent means the top level.
    std::vector<std::string> folders(const std::string &parent = "") const;
    std::vector<std::string> notes(const std::string &folder) const;

    // An empty folder name means Miscellaneous.
    void save(const std::string &folder, const std::string &note,
              const std::string &text, const std::string &editor);
    std::string load(const std::string &folder, const std::string &note) const;
    std::vector<HistoryEntry> history(const std::string &folder,
                                      const std::string &note) const;

    // Rename and move keep the note's history with it. They never overwrite.
    void renameNote(const std::string &folder, const std::string &note,
                    const std::string &newName);  // newName has no extension
    void moveNote(const std::string &folder, const std::string &note,
                  const std::string &newFolder);
    void renameFolder(const std::string &folder, const std::string &newName);
    // An empty newParent means the top level.
    void moveFolder(const std::string &folder, const std::string &newParent);

    // Location on disk of a folder, or of a note inside it.
    std::filesystem::path pathOf(const std::string &folder,
                                 const std::string &note = "") const;

    // A copy of the text is kept for each save. The index is the position in
    // history(). Saves made before this existed have no copy.
    std::filesystem::path versionsPath(const std::string &folder,
                                       const std::string &note) const;
    bool hasVersion(const std::string &folder, const std::string &note,
                    std::size_t index) const;
    std::string loadVersion(const std::string &folder, const std::string &note,
                            std::size_t index) const;

    // Version control is optional and per folder, like "git init". A folder
    // with a ".vc" marker (or inside one) keeps a copy of every save and
    // allows commits. Other folders keep only the save log.
    bool isVersioned(const std::string &folder) const;
    void initVersioning(const std::string &folder);  // throws if already on

    // A commit is a named snapshot of the saved note. Needs version control.
    // Returns the commit's number (its position in commits()).
    std::size_t commit(const std::string &folder, const std::string &note,
                       const std::string &message, const std::string &editor);
    std::vector<CommitEntry> commits(const std::string &folder,
                                     const std::string &note) const;
    std::string loadCommit(const std::string &folder, const std::string &note,
                           std::size_t index) const;
    // Hidden files that belong to a note's commits (for trashing).
    std::filesystem::path commitsPath(const std::string &folder,
                                      const std::string &note) const;
    std::filesystem::path commitsLogPath(const std::string &folder,
                                         const std::string &note) const;

private:
    std::filesystem::path root_;

    std::filesystem::path folderPath(const std::string &folder) const;
    std::filesystem::path notePath(const std::string &folder,
                                   const std::string &note) const;
};
