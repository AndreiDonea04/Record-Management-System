#include "cli/Menu.h"

#include <algorithm>
#include <ostream>
#include <utility>

#include "cli/InputReader.h"
#include "domain/Errors.h"

namespace rms {

namespace {

constexpr std::size_t kRuleWidth = 58;

}  // namespace

Menu::Menu(std::string title, InputReader& reader, std::ostream& out)
    : title_(std::move(title)), reader_(reader), out_(out) {}

void Menu::add(char key, std::string label, Action action) {
    items_.push_back(Item{key, std::move(label), std::move(action)});
}

void Menu::addSeparator() {
    items_.push_back(Item{'\0', "", nullptr});
}

std::string Menu::keys() const {
    std::string result;
    for (const Item& item : items_) {
        if (item.key != '\0') {
            result += item.key;
        }
    }
    return result;
}

void Menu::draw() {
    out_ << '\n' << std::string(kRuleWidth, '=') << '\n';
    out_ << "  " << title_ << '\n';
    if (!subtitle_.empty()) {
        out_ << "  " << subtitle_ << '\n';
    }
    out_ << std::string(kRuleWidth, '=') << '\n';

    for (const Item& item : items_) {
        if (item.key == '\0') {
            out_ << '\n';
        } else {
            out_ << "  [" << item.key << "]  " << item.label << '\n';
        }
    }

    if (!notice_.empty()) {
        out_ << '\n' << "  " << notice_ << '\n';
        notice_.clear();  // It is news only once.
    }
    out_ << '\n';
}

void Menu::run() {
    running_ = true;
    while (running_) {
        draw();
        const char chosen = reader_.readChoice("  Choose: ", keys());

        const auto found = std::find_if(items_.begin(), items_.end(), [chosen](const Item& item) {
            return item.key == chosen;
        });
        if (found == items_.end() || !found->action) {
            continue;  // readChoice only returns a key that is on the menu.
        }

        out_ << '\n';
        try {
            found->action();
        } catch (const RecordError& error) {
            // Something the program refused on purpose. The user is told why
            // and the menu comes back, exactly as if nothing had happened.
            out_ << "  " << error.what() << '\n';
            reader_.pause();
        }
    }
}

}  // namespace rms
