#include "../src/modules/individual/variant_tests.hpp"
#include <iostream>
int main() {
    int failed = 0;
    const auto tests = TaskVariant::runTests();
    for (const auto& test : tests) {
        std::cout << (test.second ? "PASS " : "FAIL ") << test.first << '\n';
        if (!test.second) ++failed;
    }
    std::cout << "Total: " << tests.size() << ", passed: "
              << tests.size() - failed << ", failed: " << failed << '\n';
    return failed == 0 ? 0 : 1;
}
