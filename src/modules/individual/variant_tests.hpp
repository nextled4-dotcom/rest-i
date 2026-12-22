#pragma once
#include "variant_credit.hpp"
#include <vector>
#include <utility>
#include <stdexcept>
namespace TaskVariant {
inline bool closeEnough(double actual, double expected) {
    return std::abs(actual - expected) <= 1e-8 * (1 + std::abs(expected));
}
inline bool valid(const std::string& json) {
    return validate(parse(json)).empty();
}
inline Output testedOutput(const std::string& json) {
    const auto in = parse(json);
    if (!validate(in).empty()) throw std::invalid_argument("Invalid test input");
    return calculate(in);
}
inline std::vector<std::pair<std::string, bool>> runTests() {
    const auto a = testedOutput(R"({"payment_type":1,"principal":120000,"annual_rate_percent":12,"term_months":12})");
    const auto d = testedOutput(R"({"payment_type":2,"principal":120000,"annual_rate_percent":12,"term_months":12})");
    const auto z = testedOutput(R"({"payment_type":1,"principal":120000,"annual_rate_percent":0,"term_months":12})");
    const auto dz = testedOutput(R"({"payment_type":2,"principal":120000,"annual_rate_percent":0,"term_months":12})");
    const auto inv = testedOutput(R"({"mode":2,"payment_type":1,"max_monthly_payment":10000,"annual_rate_percent":12,"term_months":12})");
    const auto id = testedOutput(R"({"mode":2,"payment_type":2,"max_monthly_payment":11200,"annual_rate_percent":12,"term_months":12})");
    const auto iz = testedOutput(R"({"mode":2,"payment_type":1,"max_monthly_payment":10000,"annual_rate_percent":0,"term_months":12})");
    const auto cap = testedOutput(R"({"mode":2,"payment_type":1,"max_monthly_payment":1000000000,"annual_rate_percent":0,"term_months":360})");
    const auto one = testedOutput(R"({"payment_type":2,"principal":1000,"annual_rate_percent":12,"term_months":1})");
    return {
        {"Credit: annuity first", closeEnough(a.first_payment,10661.854641401)},
        {"Credit: annuity total", closeEnough(a.total_payment,127942.255696812)},
        {"Credit: annuity equal payment", closeEnough(a.first_payment,a.last_payment)},
        {"Credit: annuity overpayment", closeEnough(a.overpayment,7942.255696812)},
        {"Credit: differentiated first", closeEnough(d.first_payment,11200)},
        {"Credit: differentiated last", closeEnough(d.last_payment,10100)},
        {"Credit: differentiated total", closeEnough(d.total_payment,127800)},
        {"Credit: differentiated interest", closeEnough(d.overpayment,7800)},
        {"Credit: zero rate annuity", closeEnough(z.first_payment,10000) && closeEnough(z.overpayment,0)},
        {"Credit: zero rate diff", closeEnough(dz.first_payment,10000) && closeEnough(dz.last_payment,10000)},
        {"Credit: inverse annuity principal", closeEnough(inv.principal,112550.774734847)},
        {"Credit: inverse annuity cap", closeEnough(inv.first_payment,10000)},
        {"Credit: inverse diff principal", closeEnough(id.principal,120000)},
        {"Credit: inverse zero", closeEnough(iz.principal,120000)},
        {"Credit: principal cap", cap.principal_capped && closeEnough(cap.principal,MAX_PRINCIPAL)},
        {"Credit: one month", closeEnough(one.first_payment,1010) && closeEnough(one.last_payment,1010)},
        {"Credit: lower principal", valid(R"({"payment_type":1,"principal":0.01,"annual_rate_percent":0,"term_months":1})")},
        {"Credit: upper boundaries", valid(R"({"payment_type":2,"principal":1e9,"annual_rate_percent":100,"term_months":360})")},
        {"Credit: minimum positive rate", valid(R"({"payment_type":1,"principal":1000,"annual_rate_percent":0.01,"term_months":360})")},
        {"Credit: minimum inverse cap", valid(R"({"mode":2,"payment_type":2,"max_monthly_payment":1,"annual_rate_percent":100,"term_months":1})")},
        {"Credit: JSON output", to_json(inv).find("\"principal_capped\":false") != std::string::npos},
        {"Credit: invalid mode", !valid(R"({"mode":3,"payment_type":1,"principal":1000,"annual_rate_percent":12,"term_months":12})")},
        {"Credit: invalid type", !valid(R"({"payment_type":0,"principal":1000,"annual_rate_percent":12,"term_months":12})")},
        {"Credit: zero principal", !valid(R"({"payment_type":1,"principal":0,"annual_rate_percent":12,"term_months":12})")},
        {"Credit: excessive principal", !valid(R"({"payment_type":1,"principal":1000000001,"annual_rate_percent":12,"term_months":12})")},
        {"Credit: negative rate", !valid(R"({"payment_type":1,"principal":1000,"annual_rate_percent":-1,"term_months":12})")},
        {"Credit: excessive rate", !valid(R"({"payment_type":1,"principal":1000,"annual_rate_percent":101,"term_months":12})")},
        {"Credit: rate below minimum", !valid(R"({"payment_type":1,"principal":1000,"annual_rate_percent":0.001,"term_months":12})")},
        {"Credit: zero term", !valid(R"({"payment_type":1,"principal":1000,"annual_rate_percent":12,"term_months":0})")},
        {"Credit: excessive term", !valid(R"({"payment_type":1,"principal":1000,"annual_rate_percent":12,"term_months":361})")},
        {"Credit: fractional term", !valid(R"({"payment_type":1,"principal":1000,"annual_rate_percent":12,"term_months":12.5})")},
        {"Credit: cap too low", !valid(R"({"mode":2,"payment_type":1,"max_monthly_payment":0.5,"annual_rate_percent":12,"term_months":12})")},
        {"Credit: incompatible fields", !valid(R"({"payment_type":1,"principal":1000,"max_monthly_payment":100,"annual_rate_percent":12,"term_months":12})")},
        {"Credit: missing field", !valid(R"({"payment_type":1,"annual_rate_percent":12,"term_months":12})")},
        {"Credit: string numeric", !valid(R"({"payment_type":1,"principal":"1000","annual_rate_percent":12,"term_months":12})")},
        {"Credit: malformed JSON", !valid(R"({"payment_type":1,})")},
        {"Credit: duplicate key", !valid(R"({"payment_type":1,"payment_type":2,"principal":1000,"annual_rate_percent":12,"term_months":12})")},
        {"Credit: unknown key", !valid(R"({"payment_type":1,"principal":1000,"annual_rate_percent":12,"term_months":12,"x":1})")},
        {"Credit: non-finite numeric", !valid(R"({"payment_type":1,"principal":1e999,"annual_rate_percent":12,"term_months":12})")},
        {"Credit: oversized body", !valid(std::string(MAX_BODY+1,' '))},
        {"Credit: trailing garbage", !valid(R"({"payment_type":1,"principal":1000,"annual_rate_percent":12,"term_months":12}x)")},
        {"Credit: empty object", !valid("{}")},
        {"Credit: non-object", !valid("[]")}
    };
}
} // namespace TaskVariant
