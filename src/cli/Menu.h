#ifndef RMS_CLI_MENU_H
#define RMS_CLI_MENU_H

// The menu on the screen and the loop that reads the choice.
//
// The menu knows nothing about records. It holds a list of entries, each one a
// key, a label and something to do, and it keeps drawing itself and running
// what was chosen until it is told to stop. Adding a seventh entry to the
// program is therefore one call to add(), not a new branch in a switch that
// grows for ever.
//
// The one thing it does know about the rest of the program is RecordError:
// every entry is run inside a try, so a message such as "No record with ID 9
// was found." is printed under the menu and the loop carries on. Without that
// each of the entries would have to repeat the same try block.

#include <functional>
#include <iosfwd>
#include <string>
#include <vector>

namespace rms {

class InputReader;

class Menu {
public:
    /// What an entry of the menu does when it is chosen.
    using Action = std::function<void()>;

    Menu(std::string title, InputReader& reader, std::ostream& out);

    /// One entry. The key is what the user types, e.g. '1' or 'q'.
    void add(char key, std::string label, Action action);

    /// A blank line between two groups of entries.
    void addSeparator();

    /// The line under the title, used to say where the records are kept.
    void setSubtitle(std::string subtitle) { subtitle_ = std::move(subtitle); }

    /// Something to show once, under the menu, the next time it is drawn.
    /// Used for "Record #4 was added." right after it happened.
    void setNotice(std::string notice) { notice_ = std::move(notice); }

    /// Draws the menu, reads a choice, runs it, and does it all again until
    /// stop() is called by one of the entries.
    void run();

    /// Ends the loop after the entry that is running has finished.
    void stop() noexcept { running_ = false; }

private:
    struct Item {
        char key = '\0';  ///< '\0' marks a separator rather than an entry.
        std::string label;
        Action action;
    };

    void draw();
    /// The keys of every real entry, which is what a choice is checked against.
    std::string keys() const;

    std::string title_;
    std::string subtitle_;
    std::string notice_;
    std::vector<Item> items_;
    InputReader& reader_;
    std::ostream& out_;
    bool running_ = false;
};

}  // namespace rms

#endif  // RMS_CLI_MENU_H
