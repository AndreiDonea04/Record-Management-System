#include "TestFramework.h"

#include <iomanip>
#include <ostream>
#include <utility>

namespace testing {

TestRegistry& TestRegistry::instance() {
    // Built the first time it is asked for, which is while the registrars are
    // running before main. A plain global could still be uninitialised then.
    static TestRegistry registry;
    return registry;
}

void TestRegistry::add(std::string suite, std::string name, Body body) {
    entries_.push_back(Entry{std::move(suite), std::move(name), std::move(body)});
}

int TestRegistry::runAll(std::ostream& out) const {
    out << "Running " << entries_.size() << " tests\n\n";

    std::size_t passed = 0;
    std::vector<std::string> failures;
    std::string currentSuite;
    std::size_t inSuite = 0;

    const auto finishSuite = [&out, &currentSuite, &inSuite] {
        if (!currentSuite.empty()) {
            out << "  " << std::left << std::setw(22) << currentSuite << inSuite << " ok\n";
        }
    };

    for (const Entry& entry : entries_) {
        if (entry.suite != currentSuite) {
            finishSuite();
            currentSuite = entry.suite;
            inSuite = 0;
        }

        try {
            entry.body();
            ++passed;
            ++inSuite;
        } catch (const TestFailure& failure) {
            failures.push_back(entry.suite + "." + entry.name + "\n      " + failure.file() +
                               ":" + std::to_string(failure.line()) + "\n      " +
                               failure.what());
        } catch (const std::exception& error) {
            failures.push_back(entry.suite + "." + entry.name +
                               "\n      threw an unexpected exception: " + error.what());
        } catch (...) {
            failures.push_back(entry.suite + "." + entry.name +
                               "\n      threw something that is not an exception");
        }
    }
    finishSuite();

    if (!failures.empty()) {
        out << "\nFailed:\n";
        for (const std::string& failure : failures) {
            out << "  " << failure << "\n\n";
        }
    }

    out << "\n" << entries_.size() << " tests, " << passed << " ok, " << failures.size()
        << " failed.\n";
    return failures.empty() ? 0 : 1;
}

}  // namespace testing
