#pragma once

#include "dg/ui/Dialog.hpp"

#include <filesystem>
#include <functional>
#include <string>
#include <vector>

namespace dg {

struct FileEntry {
    std::filesystem::path path;
    std::string name; // UTF-8
    bool directory = false;
};

// What may be opened in a directory: its sub-directories by name, then the
// files with this extension ("json"), the latest first. Hidden ones are left
// out. Empty when the directory cannot be read.
std::vector<FileEntry> listDirectory(const std::filesystem::path& directory, const std::string& extension);

// Chooses a file to open, by browsing the directories or typing its path.
class FileDialog : public Dialog {
public:
    using Choose = std::function<void(const std::filesystem::path&)>;

    FileDialog(const Fonts& fonts, std::string title, std::string extension, Choose choose);

    // Shows this directory, or the one of this file.
    void open(const std::filesystem::path& place);
    const std::filesystem::path& directory() const { return m_directory; }

    bool handle(const sf::Event& event) override;

private:
    static constexpr int Rows = 11;

    std::string m_extension;
    Choose m_choose;
    std::filesystem::path m_directory;
    std::vector<FileEntry> m_entries;
    int m_first = 0; // of the rows shown
    std::string m_error;

    void browse(const std::filesystem::path& directory);
    void scroll(int rows);
    void take(const std::filesystem::path& path);
    void layoutRows();
    void drawContent(sf::RenderTarget& target) override;
};

} // namespace dg
