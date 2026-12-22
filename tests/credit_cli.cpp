#include "../src/modules/individual/variant_credit.hpp"
#include <iostream>
int main() {
    std::string json;
    if (!std::getline(std::cin, json)) return 1;
    const auto in = TaskVariant::parse(json);
    const auto error = TaskVariant::validate(in);
    if (!error.empty()) {
        std::cerr << error << '\n';
        return 2;
    }
    std::cout << TaskVariant::to_json(TaskVariant::calculate(in)) << '\n';
    return 0;
}
