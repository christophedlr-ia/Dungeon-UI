#pragma once

#include "dg/ui/Dialog.hpp"

#include <functional>
#include <string>
#include <vector>

namespace dg {

// Asks before something which cannot be taken back lightly: "Annuler", or the
// button of the action. Enter confirms, Escape cancels.
class ConfirmDialog : public Dialog {
public:
    ConfirmDialog(const Fonts& fonts, std::string title);

    // `lines` say what would happen (UTF-8, a few short ones); `action` names
    // the button which runs `confirm`.
    void ask(std::vector<std::string> lines, std::string action, std::function<void()> confirm);

    bool handle(const sf::Event& event) override;

private:
    std::vector<std::string> m_lines;
    std::function<void()> m_confirm;

    void confirm();
    void drawContent(sf::RenderTarget& target) override;
};

} // namespace dg
