#include "dg/ui/ConfirmDialog.hpp"

#include <utility>

namespace dg {

namespace {
constexpr sf::Vector2f Size{580.f, 300.f};
constexpr float Left = 30.f, Inner = Size.x - 2.f * Left, Bottom = Size.y - 66.f;
} // namespace

ConfirmDialog::ConfirmDialog(const Fonts& fonts, std::string title) : Dialog(fonts, std::move(title), Size)
{
    const float half = (Inner - 10.f) / 2.f;
    m_buttons.push_back({{{Left, Bottom}, {half, 44.f}}, "Annuler", [this] { close(); }, {}});
    m_buttons.push_back({{{Left + half + 10.f, Bottom}, {half, 44.f}}, "", [this] { confirm(); }, {}, true});
}

void ConfirmDialog::ask(std::vector<std::string> lines, std::string action, std::function<void()> confirm)
{
    m_lines = std::move(lines);
    m_buttons[1].text = std::move(action);
    m_confirm = std::move(confirm);
    open();
}

void ConfirmDialog::confirm()
{
    close();
    if (const auto action = std::exchange(m_confirm, {}))
        action();
}

bool ConfirmDialog::handle(const sf::Event& event)
{
    if (!isOpen())
        return false;
    if (const auto* key = event.getIf<sf::Event::KeyPressed>(); key && key->code == sf::Keyboard::Key::Enter) {
        confirm();
        return true;
    }
    return Dialog::handle(event);
}

void ConfirmDialog::drawContent(sf::RenderTarget& target)
{
    float y = 96.f;
    for (const std::string& line : m_lines) {
        drawText(target, m_fonts.regular, utf8(line), 18, {Size.x / 2.f, y}, theme::Text, Align::Center);
        y += 28.f;
    }
}

} // namespace dg
