#ifndef RMS_CLI_INPUTREADER_H
#define RMS_CLI_INPUTREADER_H

// Everything the program reads from the keyboard goes through this class.
//
// A prompt is asked again and again until the answer is one the program can
// use, and the reason it was refused is printed in between. That means no
// caller ever has to think about what happens when the user types "nineteen"
// where a year was wanted.
//
// The checks are not written out again here. A check is handed in as a
// function, and in practice that function is one of the Validator methods, so
// a value typed at the keyboard is held to exactly the rule that the Book
// class would have applied anyway.
//
// The streams are given to the constructor rather than taken from std::cin and
// std::cout, so a test can feed the menu a script and read back what it said.

#include <functional>
#include <iosfwd>
#include <stdexcept>
#include <string>

namespace rms {

/// Thrown when the input ends: the user pressed Ctrl+Z (Ctrl+D on Linux), or a
/// file being piped in ran out. There is nothing left to ask, so the program
/// stops asking.
class InputAborted : public std::runtime_error {
public:
    InputAborted() : std::runtime_error("The input ended.") {}
};

class InputReader {
public:
    /// A check that throws ValidationError when the text is not allowed.
    using TextCheck = std::function<void(const std::string&)>;

    InputReader(std::istream& in, std::ostream& out) : in_(in), out_(out) {}

    /// One line, with the spaces at both ends removed. Throws InputAborted at
    /// the end of the input.
    std::string readLine(const std::string& prompt);

    /// A whole number between min and max, asking again until there is one.
    int readInt(const std::string& prompt, int minimum, int maximum);

    /// The same, but an empty line means the fallback. The prompt shows it.
    int readIntOrDefault(const std::string& prompt, int minimum, int maximum, int fallback);

    /// Text that passes the check, asking again until it does.
    std::string readText(const std::string& prompt, const TextCheck& check);

    /// Text that passes the check, where an empty line keeps what is there
    /// already. This is what makes editing a record pleasant: the user only
    /// types the fields they want to change and presses Enter through the rest.
    std::string readTextOrKeep(const std::string& prompt,
                               const std::string& current,
                               const TextCheck& check);

    /// y or n. An empty line means the fallback.
    bool readYesNo(const std::string& prompt, bool fallback);

    /// One of the given characters, whatever the case. Used by the menu.
    char readChoice(const std::string& prompt, const std::string& allowed);

    /// Waits for Enter, so a table is still on the screen when it is read.
    void pause(const std::string& message = "Press Enter to go back to the menu...");

private:
    /// Prints why the last answer was no good.
    void complain(const std::string& reason);

    std::istream& in_;
    std::ostream& out_;
};

}  // namespace rms

#endif  // RMS_CLI_INPUTREADER_H
