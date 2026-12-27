#pragma once

#include <cstddef>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "project/ZipArchive.h"

namespace colorizing::project {

// An unpacked project: a folder, named like a project file ("<name>.cdmd"), that holds the
// entries of the project file (ProjectFile.h) as files, one per entry under the entry's name
// (frames/<uuid>.bin ...). It is made for version control: a save rewrites only the entries
// whose content changed and removes the entries the project no longer has, and it leaves
// every other file of the folder alone (.git, a README), apart from the line the folder's
// .gitignore gets (ignoringProjectFiles()). saveProjectFile() and loadProjectFile() take
// either; a path that is a folder is an unpacked project.

// Whether the path is a folder.
[[nodiscard]] bool isProjectFolder(const std::string& path);

// Whether an entry name can be a file of a project folder: segments of letters, digits, '.',
// '_' and '-' separated by '/', none of them "." or "..". Every name the project file writes
// is one; a name from a damaged file that is not is never turned into a path.
[[nodiscard]] bool isValidEntryName(const std::string& name);

// Whether the entry belongs to the project file's layout, so that a folder save may remove it
// when the project no longer has it: the JSON entries at the top and everything under frames/,
// masks/, backgrounds/, sprites/, team/ and unsupported/.
[[nodiscard]] bool isProjectEntryName(const std::string& name);

// The project folder for a folder the user chose (a folder picker, not a file dialog: Windows'
// save dialog cannot choose a folder that exists): the chosen folder itself when it holds an
// unpacked project (its manifest.json) or is an empty or new folder named like a project
// file, else the folder `<name>.cdmd` in it (`<name>_unpacked.cdmd` when a project file has
// that name there).
[[nodiscard]] std::string unpackedProjectFolderFor(const std::string& chosen,
                                                   const std::string& name);

// The entries of a project file or a project folder, by the path.
class ProjectEntryReader {
public:
    explicit ProjectEntryReader(const std::string& path);

    [[nodiscard]] bool isOpen() const;
    [[nodiscard]] bool contains(const std::string& name) const;
    // Nothing for an entry that is missing or cannot be read; error() then says which.
    [[nodiscard]] std::optional<std::string> read(const std::string& name);
    // A folder's entries are the files of the project's layout (isProjectEntryName()).
    [[nodiscard]] std::vector<std::string> entryNames() const;
    [[nodiscard]] const std::string& error() const { return m_error; }

private:
    std::unique_ptr<ZipReader> m_zip;
    std::string m_folder;
    std::string m_error;
};

// The content of a project folder's .gitignore, from its present one (empty without one): with
// a line that keeps project files (*.cdmd) out of the repository, such as an autosave or a
// packed copy of the project, which are large and hold nothing the folder does not. A
// .gitignore that names *.cdmd in any way, "!*.cdmd" too, is returned as it is.
[[nodiscard]] std::string ignoringProjectFiles(const std::string& gitignore);

// Makes the folder hold the entries: writes each entry whose file is missing or differs
// (through a temporary file renamed into place), and removes the files of the project's layout
// that are not among the entries, with the folders they leave empty; its .gitignore becomes
// ignoringProjectFiles(). Creates the folder when it does not exist. Returns an error text,
// empty on success.
[[nodiscard]] std::string writeProjectFolder(const std::string& path,
                                             const std::map<std::string, std::string>& entries);

}  // namespace colorizing::project
