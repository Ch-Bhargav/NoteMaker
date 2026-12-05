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

private:
    std::filesystem::path root_;

    std::filesystem::path folderPath(const std::string &folder) const;
    std::filesystem::path notePath(const std::string &folder,
                                   const std::string &note) const;
};
