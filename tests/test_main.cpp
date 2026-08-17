// Runs every test that registered itself.
//
// The tests do not appear in a list here: writing TEST(...) in any file under
// tests/ is enough, because the macro builds an object whose constructor adds
// the test to the registry before main starts.

#include <iostream>

#include "TestFramework.h"

int main() {
    return ::testing::TestRegistry::instance().runAll(std::cout);
}
