#ifndef RMS_TESTS_TESTFRAMEWORK_H
#define RMS_TESTS_TESTFRAMEWORK_H

// A very small test framework, so the project needs nothing installed to be
// checked. It does the three things the tests here actually want:
//
//   TEST(Book, refusesAnEmptyTitle) { ... }   writes and registers a test
//   CHECK(condition)                          fails the test if it is false
//   CHECK_EQ(actual, expected)                the same, and prints both values
//   CHECK_THROWS(ValidationError, expr)       fails unless that is thrown
//
// A test that fails throws, is caught by the runner, and is printed with the
// file and the line. The tests that come after it still run, so one broken
// thing does not hide the state of everything else.

#include <exception>
#include <functional>
#include <iosfwd>
#include <sstream>
#include <string>
#include <vector>

namespace testing {

/// Thrown by a check that did not hold.
class TestFailure : public std::exception {
public:
    TestFailure(std::string message, const char* file, int line)
        : message_(std::move(message)), file_(file), line_(line) {}

    const char* what() const noexcept override { return message_.c_str(); }
    const char* file() const noexcept { return file_; }
    int line() const noexcept { return line_; }

private:
    std::string message_;
    const char* file_;
    int line_;
};

[[noreturn]] inline void fail(const std::string& message, const char* file, int line) {
    throw TestFailure(message, file, line);
}

/// Anything that can be streamed, as text for a failure message.
template <typename Value>
std::string show(const Value& value) {
    std::ostringstream stream;
    stream << value;
    return stream.str();
}

inline std::string show(bool value) { return value ? "true" : "false"; }

inline void check(bool condition, const char* text, const char* file, int line) {
    if (!condition) {
        fail(std::string("expected ") + text + " to be true", file, line);
    }
}

template <typename Actual, typename Expected>
void checkEqual(const Actual& actual,
                const Expected& expected,
                const char* actualText,
                const char* file,
                int line) {
    if (!(actual == expected)) {
        fail(std::string(actualText) + " is " + show(actual) + ", expected " + show(expected),
             file, line);
    }
}

/// Every test in the program, in the order they were written.
class TestRegistry {
public:
    using Body = std::function<void()>;

    struct Entry {
        std::string suite;
        std::string name;
        Body body;
    };

    static TestRegistry& instance();

    void add(std::string suite, std::string name, Body body);

    /// Runs the lot and prints what happened. Hands back 0 when all passed,
    /// which is what the test program returns to make or to a build server.
    int runAll(std::ostream& out) const;

private:
    std::vector<Entry> entries_;
};

/// Exists only so that writing a test also registers it, before main starts.
struct Registrar {
    Registrar(std::string suite, std::string name, TestRegistry::Body body) {
        TestRegistry::instance().add(std::move(suite), std::move(name), std::move(body));
    }
};

}  // namespace testing

// --- what the tests are written with -----------------------------------------

#define TEST(suite, name)                                                          \
    static void rms_test_##suite##_##name();                                       \
    static const ::testing::Registrar rms_registrar_##suite##_##name(              \
        #suite, #name, rms_test_##suite##_##name);                                 \
    static void rms_test_##suite##_##name()

#define CHECK(condition) ::testing::check((condition), #condition, __FILE__, __LINE__)

#define CHECK_EQ(actual, expected) \
    ::testing::checkEqual((actual), (expected), #actual, __FILE__, __LINE__)

#define CHECK_THROWS(Type, expression)                                                    \
    do {                                                                                  \
        bool rms_thrown = false;                                                          \
        try {                                                                             \
            expression;                                                                   \
        } catch (const Type&) {                                                           \
            rms_thrown = true;                                                            \
        } catch (const std::exception& rms_other) {                                       \
            ::testing::fail("expected " #Type " from " #expression                        \
                            " but something else was thrown: " +                          \
                                std::string(rms_other.what()),                            \
                            __FILE__, __LINE__);                                          \
        }                                                                                 \
        if (!rms_thrown) {                                                                \
            ::testing::fail("expected " #Type " from " #expression                        \
                            " but nothing was thrown",                                    \
                            __FILE__, __LINE__);                                          \
        }                                                                                 \
    } while (false)

#define CHECK_NO_THROW(expression)                                                        \
    do {                                                                                  \
        try {                                                                             \
            expression;                                                                   \
        } catch (const std::exception& rms_other) {                                       \
            ::testing::fail("expected " #expression " not to throw, but it threw: " +     \
                                std::string(rms_other.what()),                            \
                            __FILE__, __LINE__);                                          \
        }                                                                                 \
    } while (false)

#endif  // RMS_TESTS_TESTFRAMEWORK_H
