#include "dg/ui/FileDialog.hpp"

#include "check.hpp"

#include <fstream>

using namespace dg;

namespace {

void touch(const std::filesystem::path& path, int age)
{
    std::ofstream(path) << "{}";
    std::filesystem::last_write_time(path, std::filesystem::file_time_type::clock::now() - std::chrono::hours(age));
}

} // namespace

int main()
{
    const auto root = std::filesystem::temp_directory_path() / "dungeon-ui-files-test";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root / "zeta");
    std::filesystem::create_directories(root / "alpha");
    std::filesystem::create_directories(root / ".hidden");
    touch(root / "old.json", 48);
    touch(root / "new.json", 1);
    touch(root / "middle.json", 10);
    touch(root / "notes.txt", 0);
    touch(root / ".secret.json", 0);

    // To save, the extension is added when missing.
    CHECK(withExtension(root / "donjon", "json") == root / "donjon.json");
    CHECK(withExtension(root / "donjon.json", "json") == root / "donjon.json");
    CHECK(withExtension(root / "donjon.v2", "json") == root / "donjon.v2.json");

    const std::vector<FileEntry> entries = listDirectory(root, "json");
    CHECK(entries.size() == 5);
    if (entries.size() == 5) {
        // Directories by name, then the latest files first.
        CHECK(entries[0].directory && entries[0].name == "alpha");
        CHECK(entries[1].directory && entries[1].name == "zeta");
        CHECK(!entries[2].directory && entries[2].name == "new.json");
        CHECK(entries[3].name == "middle.json" && entries[4].name == "old.json");
        CHECK(entries[4].path == root / "old.json");
    }
    CHECK(listDirectory(root / "missing", "json").empty());
    CHECK(listDirectory(root, "txt").size() == 3);
    std::filesystem::remove_all(root);
    return failures ? 1 : 0;
}
