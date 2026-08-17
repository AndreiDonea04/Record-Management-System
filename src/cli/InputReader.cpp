#include "cli/InputReader.h"

#include <algorithm>
#include <cctype>
#include <istream>
#include <ostream>
#include <string>

#include "domain/Errors.h"
#include "domain/Validator.h"

namespace rms {

namespace {

/// A whole number and nothing else. Says no to "12x", "" and "9999999999".
bool parseInt(const std::string& text, int& value) {
    if (text.empty()) {
        return false;
    }
    try {
        std::size_t consumed = 0;
        const int parsed = std::stoi(text, &consumed);
        if (consumed != text.size()) {
            return false;
        }
        value = parsed;
        return true;
    } catch (const std::invalid_argument&) {
        return false;
    } catch (const std::out_of_range&) {
        return false;
    }
}

}  // namespace

std::string InputReader::readLine(const std::string& prompt) {
    out_ << prompt;
    out_.flush();
    std::string line;
    if (!std::getline(in_, line)) {
        out_ << '\n';
        throw InputAborted();
    }
    return Validator::trim(line);
}

void InputReader::complain(const std::string& reason) {
    out_ << "  " << reason << " Please try again.\n";
}

int InputReader::readInt(const std::string& prompt, int minimum, int maximum) {
    for (;;) {
        const std::string line = readLine(prompt);
        int value = 0;
        if (!parseInt(line, value)) {
            complain("That is not a whole number.");
            continue;
        }
        if (value < minimum || value > maximum) {
            complain("The number must be between " + std::to_string(minimum) + " and " +
                     std::to_string(maximum) + ".");
            continue;
        }
        return value;
    }
}

int InputReader::readIntOrDefault(const std::string& prompt,
                                  int minimum,
                                  int maximum,
                                  int fallback) {
    const std::string fullPrompt = prompt + " [" + std::to_string(fallback) + "]: ";
    for (;;) {
        const std::string line = readLine(fullPrompt);
        if (line.empty()) {
            return fallback;
        }
        int value = 0;
        if (!parseInt(line, value)) {
            complain("That is not a whole number.");
            continue;
        }
        if (value < minimum || value > maximum) {
            complain("The number must be between " + std::to_string(minimum) + " and " +
                     std::to_string(maximum) + ".");
            continue;
        }
        return value;
    }
}

std::string InputReader::readText(const std::string& prompt, const TextCheck& check) {
    for (;;) {
        const std::string line = readLine(prompt);
        try {
            check(line);
            return line;
        } catch (const ValidationError& error) {
            complain(error.what());
        }
    }
}

std::string InputReader::readTextOrKeep(const std::string& prompt,
                                        const std::string& current,
                                        const TextCheck& check) {
    const std::string shown = current.empty() ? "-" : current;
    const std::string fullPrompt = prompt + " [" + shown + "]: ";
    for (;;) {
        const std::string line = readLine(fullPrompt);
        if (line.empty()) {
            return current;
        }
        try {
            check(line);
            return line;
        } catch (const ValidationError& error) {
            complain(error.what());
        }
    }
}

bool InputReader::readYesNo(const std::string& prompt, bool fallback) {
    const std::string fullPrompt = prompt + (fallback ? " [Y/n]: " : " [y/N]: ");
    for (;;) {
        std::string line = readLine(fullPrompt);
        if (line.empty()) {
            return fallback;
        }
        std::transform(line.begin(), line.end(), line.begin(), [](unsigned char character) {
            return static_cast<char>(std::tolower(character));
        });
        if (line == "y" || line == "yes") {
            return true;
        }
        if (line == "n" || line == "no") {
            return false;
        }
        complain("Please answer y or n.");
    }
}

char InputReader::readChoice(const std::string& prompt, const std::string& allowed) {
    for (;;) {
        const std::string line = readLine(prompt);
        if (line.size() == 1) {
            const char chosen = static_cast<char>(
                std::tolower(static_cast<unsigned char>(line[0])));
            if (allowed.find(chosen) != std::string::npos) {
                return chosen;
            }
        }
        complain("There is no such choice on the menu.");
    }
}

void InputReader::pause(const std::string& message) {
    out_ << '\n' << message;
    out_.flush();
    std::string line;
    // The end of the input is not worth an exception here: there is nothing
    // left to wait for, so the program simply carries on and shuts down.
    std::getline(in_, line);
    out_ << '\n';
}

}  // namespace rms
