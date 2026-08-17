#ifndef RMS_DOMAIN_VALIDATOR_H
#define RMS_DOMAIN_VALIDATOR_H

// One place where it is decided what a field of a record is allowed to hold.
//
// Both the menu and the Book class ask this class, so a value typed by the
// user and a value read back from the data file are held to the same rule. The
// check functions throw ValidationError; the `is...` functions only answer yes
// or no, which is what the menu needs to ask again without an exception.

#include <string>

namespace rms {

class Validator {
public:
    // --- what fits ----------------------------------------------------------
    static constexpr int kMinId = 1;
    static constexpr int kMaxId = 999999;
    static constexpr std::size_t kMaxTitle = 120;
    static constexpr std::size_t kMaxAuthor = 80;
    static constexpr std::size_t kMaxGenre = 40;
    /// The year printing was invented; nothing older can be a book record.
    static constexpr int kMinYear = 1450;

    /// The current year plus one, so a book announced for next year is allowed
    /// and the program does not go stale as the years pass.
    static int maxYear();

    // --- the checks, which throw ValidationError ----------------------------
    static void checkId(int id);
    static void checkTitle(const std::string& title);
    static void checkAuthor(const std::string& author);
    static void checkYear(int year);
    static void checkGenre(const std::string& genre);

    // --- the same checks, without an exception ------------------------------
    static bool isValidId(int id) noexcept;
    static bool isValidYear(int year) noexcept;

    // --- tidying up ---------------------------------------------------------
    /// Removes the spaces and tabs at both ends of the text.
    static std::string trim(const std::string& text);

    /// True when the text holds a control character, which would break the
    /// layout of the table and the lines of the data file.
    static bool hasControlCharacter(const std::string& text) noexcept;

private:
    /// The shared part of the three text checks.
    static void checkText(const std::string& value,
                          const std::string& field,
                          std::size_t maxLength,
                          bool allowEmpty);
};

}  // namespace rms

#endif  // RMS_DOMAIN_VALIDATOR_H
