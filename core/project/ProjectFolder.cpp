#include "project/ProjectFolder.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <sstream>
#include <system_error>

#include "platform/Utf8Path.h"

namespace colorizing::project {

namespace {

namespace fs = std::filesystem;

constexpr const char* kTopEntries[] = {"manifest.json", "order.json", "editor.json",
                                       "lights.json", "palettes.json"};
constexpr const char* kEntryFolders[] = {"frames", "masks", "backgrounds", "sprites", "team",
                                         "unsupported"};

fs::path entryPath(const std::string& folder, const std::string& name)
{
    // Valid names only (isValidEntryName()): their '/' separates folders on every platform.
    return platform::pathFromUtf8(folder) / platform::pathFromUtf8(name);
}

std::optional<std::string> readFile(const fs::path& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    if (in.bad()) {
        return std::nullopt;
    }
    return bytes;
}

// Writes a file of the folder, through a temporary file renamed into place, unless it has the
// content already. Returns an error text, empty on success.
std::string writeFile(const fs::path& target, const std::string& name, const std::string& bytes)
{
    // An unchanged file is kept, so that version control sees only real changes.
    if (const std::optional<std::string> present = readFile(target); present == bytes) {
        return {};
    }
    std::error_code error;
    fs::create_directories(target.parent_path(), error);
    if (error) {
        return "could not create the folder of " + name + ": " + error.message();
    }
    fs::path temporary = target;
    temporary += ".saving";
    {
        std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
        out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        out.close();
        if (!out) {
            fs::remove(temporary, error);
            return "could not write " + name + " of the project folder";
        }
    }
    fs::rename(temporary, target, error);
    if (error) {
        std::error_code ignored;
        fs::remove(temporary, ignored);
        return "could not replace " + name + " of the project folder: " + error.message();
    }
    return {};
}

}  // namespace

bool isProjectFolder(const std::string& path)
{
    std::error_code error;
    return !path.empty() && fs::is_directory(platform::pathFromUtf8(path), error);
}

bool isValidEntryName(const std::string& name)
{
    if (name.empty() || name.front() == '/' || name.back() == '/') {
        return false;
    }
    std::size_t start = 0;
    while (start <= name.size()) {
        const std::size_t end = std::min(name.find('/', start), name.size());
        const std::string segment = name.substr(start, end - start);
        if (segment.empty() || segment == "." || segment == "..") {
            return false;
        }
        for (const char c : segment) {
            const bool allowed = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                                 (c >= '0' && c <= '9') || c == '.' || c == '_' || c == '-';
            if (!allowed) {
                return false;
            }
        }
        start = end + 1;
    }
    return true;
}

bool isProjectEntryName(const std::string& name)
{
    if (!isValidEntryName(name)) {
        return false;
    }
    for (const char* top : kTopEntries) {
        if (name == top) {
            return true;
        }
    }
    for (const char* folder : kEntryFolders) {
        const std::string prefix = std::string(folder) + "/";
        if (name.size() > prefix.size() && name.compare(0, prefix.size(), prefix) == 0) {
            return true;
        }
    }
    return false;
}

std::string unpackedProjectFolderFor(const std::string& chosen, const std::string& name)
{
    std::error_code error;
    const fs::path folder = platform::pathFromUtf8(chosen);
    if (fs::is_regular_file(folder / "manifest.json", error)) {
        return chosen;
    }
    std::string extension = platform::utf8FromPath(folder.extension());
    std::transform(extension.begin(), extension.end(), extension.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    if (extension == ".cdmd" &&
        (!fs::exists(folder, error) || (fs::is_directory(folder, error) &&
                                        fs::is_empty(folder, error)))) {
        return chosen;
    }
    // A folder cannot have the name of the project file beside it (the project saved as a
    // file, as it usually is).
    const fs::path inside = folder / platform::pathFromUtf8(name + ".cdmd");
    if (fs::exists(inside, error) && !fs::is_directory(inside, error)) {
        return platform::utf8FromPath(folder / platform::pathFromUtf8(name + "_unpacked.cdmd"));
    }
    return platform::utf8FromPath(inside);
}

ProjectEntryReader::ProjectEntryReader(const std::string& path)
{
    if (isProjectFolder(path)) {
        m_folder = path;
        return;
    }
    m_zip = std::make_unique<ZipReader>(path);
    if (!m_zip->isOpen()) {
        m_error = m_zip->error();
    }
}

bool ProjectEntryReader::isOpen() const
{
    return m_zip ? m_zip->isOpen() : !m_folder.empty();
}

bool ProjectEntryReader::contains(const std::string& name) const
{
    if (m_zip) {
        return m_zip->contains(name);
    }
    std::error_code error;
    return isValidEntryName(name) && fs::is_regular_file(entryPath(m_folder, name), error);
}

std::optional<std::string> ProjectEntryReader::read(const std::string& name)
{
    if (m_zip) {
        std::optional<std::string> bytes = m_zip->read(name);
        if (!bytes) {
            m_error = m_zip->error();
        }
        return bytes;
    }
    if (!isValidEntryName(name)) {
        m_error = "the entry name '" + name + "' cannot be a file of a project folder";
        return std::nullopt;
    }
    std::optional<std::string> bytes = readFile(entryPath(m_folder, name));
    if (!bytes) {
        m_error = "could not read " + name + " of the project folder";
    }
    return bytes;
}

std::vector<std::string> ProjectEntryReader::entryNames() const
{
    if (m_zip) {
        return m_zip->entryNames();
    }
    std::vector<std::string> names;
    std::error_code error;
    const fs::path root = platform::pathFromUtf8(m_folder);
    for (fs::recursive_directory_iterator it(root, error), end; !error && it != end;
         it.increment(error)) {
        if (!it->is_regular_file(error)) {
            continue;
        }
        std::string name = platform::utf8FromPath(it->path().lexically_relative(root));
        std::replace(name.begin(), name.end(), '\\', '/');
        if (isProjectEntryName(name)) {
            names.push_back(std::move(name));
        }
    }
    std::sort(names.begin(), names.end());
    return names;
}

std::string ignoringProjectFiles(const std::string& gitignore)
{
    constexpr const char* kPattern = "*.cdmd";
    std::istringstream lines(gitignore);
    for (std::string line; std::getline(lines, line);) {
        if (line.compare(0, 1, "#") != 0 && line.find(kPattern) != std::string::npos) {
            return gitignore;
        }
    }
    const std::string newline = gitignore.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    std::string content = gitignore;
    if (!content.empty() && content.back() != '\n') {
        content += newline;
    }
    return content + kPattern + newline;
}

std::string writeProjectFolder(const std::string& path,
                               const std::map<std::string, std::string>& entries)
{
    std::error_code error;
    const fs::path root = platform::pathFromUtf8(path);
    fs::create_directories(root, error);
    if (error || !fs::is_directory(root, error)) {
        return "could not create the project folder: " + error.message();
    }
    for (const auto& [name, bytes] : entries) {
        if (!isProjectEntryName(name)) {
            return "the entry name '" + name + "' cannot be a file of a project folder";
        }
        if (std::string failed = writeFile(entryPath(path, name), name, bytes);
            !failed.empty()) {
            return failed;
        }
    }

    const fs::path gitignore = root / ".gitignore";
    const std::optional<std::string> ignored = readFile(gitignore);
    // One that is there but cannot be read is left alone.
    if (ignored || !fs::exists(gitignore, error)) {
        if (std::string failed =
                writeFile(gitignore, ".gitignore", ignoringProjectFiles(ignored.value_or("")));
            !failed.empty()) {
            return failed;
        }
    }

    // The project's files it no longer has, and the folders that leaves empty.
    const ProjectEntryReader present(path);
    for (const std::string& name : present.entryNames()) {
        if (entries.count(name)) {
            continue;
        }
        fs::remove(entryPath(path, name), error);
        if (error) {
            return "could not remove " + name + " of the project folder: " + error.message();
        }
    }
    std::vector<fs::path> folders;
    for (fs::recursive_directory_iterator it(root, error), end; !error && it != end;
         it.increment(error)) {
        if (it->is_directory(error)) {
            const std::string name = platform::utf8FromPath(it->path().lexically_relative(root));
            const std::string first = name.substr(0, name.find_first_of("/\\"));
            if (std::any_of(std::begin(kEntryFolders), std::end(kEntryFolders),
                            [&](const char* folder) { return first == folder; })) {
                folders.push_back(it->path());
            }
        }
    }
    // The deepest first, so that a folder emptied by its subfolders goes too.
    std::sort(folders.begin(), folders.end(), [](const fs::path& a, const fs::path& b) {
        return a.native().size() > b.native().size();
    });
    for (const fs::path& folder : folders) {
        if (fs::is_empty(folder, error) && !error) {
            fs::remove(folder, error);
        }
        error.clear();
    }
    return {};
}

}  // namespace colorizing::project
