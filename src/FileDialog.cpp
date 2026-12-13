#include "dg/ui/FileDialog.hpp"

#include <algorithm>
#include <system_error>
#include <utility>

namespace dg {

namespace {

constexpr sf::Vector2f Size{720.f, 670.f};
constexpr float Left = 30.f, Inner = Size.x - 2.f * Left;
constexpr float FieldY = 92.f, RowsY = 142.f, RowHeight = 34.f, RowGap = 4.f;
constexpr float Bottom = Size.y - 66.f;
constexpr std::size_t FirstRow = 3; // after the parent, cancel and open buttons

std::string toUtf8(const std::filesystem::path& path)
{
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}

std::filesystem::path fromUtf8(const std::string& text)
{
    return std::filesystem::path(std::u8string(text.begin(), text.end()));
}

bool hidden(const std::string& name)
{
    return name.empty() || name[0] == '.';
}

} // namespace

std::vector<FileEntry> listDirectory(const std::filesystem::path& directory, const std::string& extension)
{
    struct Found {
        FileEntry entry;
        std::filesystem::file_time_type time;
    };
    std::vector<Found> found;
    std::error_code ec;
    for (std::filesystem::directory_iterator it(directory, std::filesystem::directory_options::skip_permission_denied, ec), end; !ec && it != end;
         it.increment(ec)) {
        const std::filesystem::path& path = it->path();
        FileEntry entry{path, toUtf8(path.filename()), it->is_directory(ec)};
        if (ec || hidden(entry.name))
            continue;
        if (!entry.directory && (!it->is_regular_file(ec) || path.extension() != "." + extension))
            continue;
        found.push_back({std::move(entry), it->last_write_time(ec)});
    }
    std::sort(found.begin(), found.end(), [](const Found& a, const Found& b) {
        if (a.entry.directory != b.entry.directory)
            return a.entry.directory;
        if (a.entry.directory || a.time == b.time)
            return a.entry.name < b.entry.name;
        return a.time > b.time;
    });
    std::vector<FileEntry> out;
    for (Found& f : found)
        out.push_back(std::move(f.entry));
    return out;
}

std::filesystem::path withExtension(std::filesystem::path path, const std::string& extension)
{
    if (path.extension() != "." + extension)
        path += "." + extension;
    return path;
}

FileDialog::FileDialog(const Fonts& fonts, std::string title, std::string extension, Choose choose, Mode mode)
    : Dialog(fonts, std::move(title), Size), m_extension(std::move(extension)), m_choose(std::move(choose)), m_mode(mode)
{
    m_fields.push_back({{{Left, FieldY}, {Inner - 118.f, 38.f}}, TextField(1024), [this] { take(fromUtf8(m_fields[0].input.text())); },
        [this] { return toUtf8(m_mode == Mode::Save ? m_directory / fromUtf8(m_name) : m_directory); }});
    m_buttons.push_back({{{Left + Inner - 110.f, FieldY}, {110.f, 38.f}}, "Remonter", [this] { browse(m_directory.parent_path()); }, {}, false, {}, {},
        [this] { return m_directory.has_relative_path(); }});
    const float half = (Inner - 10.f) / 2.f;
    m_buttons.push_back({{{Left, Bottom}, {half, 44.f}}, "Annuler", [this] { close(); }, {}});
    m_buttons.push_back({{{Left + half + 10.f, Bottom}, {half, 44.f}}, m_mode == Mode::Save ? "Enregistrer" : "Ouvrir", [this] { take(fromUtf8(m_fields[0].input.text())); }, {}, true});
    for (int i = 0; i < Rows; ++i)
        m_buttons.push_back({{}, {}, [this, i] {
                                 const auto index = static_cast<std::size_t>(m_first + i);
                                 if (index < m_entries.size())
                                     take(m_entries[index].path);
                             },
            {}});
}

void FileDialog::open(const std::filesystem::path& place)
{
    std::error_code ec;
    const bool directory = std::filesystem::is_directory(place, ec);
    if (m_mode == Mode::Save && !directory && place.has_filename())
        m_name = toUtf8(place.filename());
    m_replace.clear();
    browse(directory ? place : place.parent_path());
    Dialog::open();
}

void FileDialog::browse(const std::filesystem::path& directory)
{
    std::error_code ec;
    std::filesystem::path absolute = std::filesystem::absolute(directory, ec);
    m_directory = ec ? directory : absolute.lexically_normal();
    if (m_directory.has_relative_path() && !m_directory.has_filename())
        m_directory = m_directory.parent_path(); // no trailing separator
    m_entries = listDirectory(m_directory, m_extension);
    m_first = 0;
    m_error.clear();
    if (!std::filesystem::is_directory(m_directory, ec))
        m_error = "Ce dossier est introuvable.";
    m_fields[0].input.setText(toUtf8(m_mode == Mode::Save && !m_name.empty() ? m_directory / fromUtf8(m_name) : m_directory));
    m_fields[0].input.blur();
    layoutRows();
}

void FileDialog::scroll(int rows)
{
    const int most = std::max(0, static_cast<int>(m_entries.size()) - Rows);
    m_first = std::clamp(m_first + rows, 0, most);
    layoutRows();
}

void FileDialog::take(const std::filesystem::path& path)
{
    std::error_code ec;
    if (std::filesystem::is_directory(path, ec)) {
        browse(path);
    } else if (m_mode == Mode::Save) {
        const std::filesystem::path file = withExtension(path, m_extension);
        if (!std::filesystem::is_directory(file.parent_path(), ec)) {
            m_error = "Ce dossier est introuvable.";
        } else if (std::filesystem::exists(file, ec) && m_replace != file) {
            // Shown in the field: choosing it again replaces it.
            m_replace = file;
            m_name = toUtf8(file.filename());
            m_fields[0].input.setText(toUtf8(file));
            m_error = toUtf8(file.filename()) + " existe déjà : enregistrer encore pour le remplacer.";
        } else {
            m_name = toUtf8(file.filename());
            close();
            m_choose(file);
        }
    } else if (std::filesystem::is_regular_file(path, ec)) {
        close();
        m_choose(path);
    } else {
        m_error = "Introuvable : " + toUtf8(path.filename());
    }
}

void FileDialog::layoutRows()
{
    for (int i = 0; i < Rows; ++i) {
        Button& b = m_buttons[FirstRow + static_cast<std::size_t>(i)];
        const auto index = static_cast<std::size_t>(m_first + i);
        if (index >= m_entries.size()) {
            b.rect = {{-1e4f, -1e4f}, {0.f, 0.f}}; // hidden
            continue;
        }
        b.rect = {{Left, RowsY + static_cast<float>(i) * (RowHeight + RowGap)}, {Inner, RowHeight}};
        b.text = m_entries[index].directory ? m_entries[index].name + "  /" : m_entries[index].name;
    }
}

bool FileDialog::handle(const sf::Event& event)
{
    if (!isOpen())
        return false;
    if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>()) {
        scroll(wheel->delta > 0.f ? -2 : 2);
        return true;
    }
    if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && !m_fields[0].input.focused()) {
        if (key->code == sf::Keyboard::Key::PageDown || key->code == sf::Keyboard::Key::Down) {
            scroll(key->code == sf::Keyboard::Key::Down ? 1 : Rows - 1);
            return true;
        }
        if (key->code == sf::Keyboard::Key::PageUp || key->code == sf::Keyboard::Key::Up) {
            scroll(key->code == sf::Keyboard::Key::Up ? -1 : 1 - Rows);
            return true;
        }
        if (key->code == sf::Keyboard::Key::Backspace) {
            browse(m_directory.parent_path());
            return true;
        }
    }
    return Dialog::handle(event);
}

void FileDialog::drawContent(sf::RenderTarget& target)
{
    const float listBottom = RowsY + Rows * (RowHeight + RowGap);
    std::string status = m_error;
    if (status.empty()) {
        const auto files = std::count_if(m_entries.begin(), m_entries.end(), [](const FileEntry& e) { return !e.directory; });
        status = files == 0 ? "Aucun fichier ." + m_extension + " ici."
                            : std::to_string(files) + (files > 1 ? " fichiers" : " fichier") + ", les plus récents en premier";
        if (static_cast<int>(m_entries.size()) > Rows)
            status += " · molette pour défiler";
    }
    drawText(target, m_fonts.regular, utf8(status), 15, {Left, listBottom + 2.f}, m_error.empty() ? theme::Muted : sf::Color(214, 90, 80));
}

} // namespace dg
