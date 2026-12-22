#pragma once
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <limits>
#include <locale>
#include <map>
#include <regex>
#include <sstream>
#include <string>

namespace TaskVariant {
constexpr double MIN_PRINCIPAL = 0.01;
constexpr double MAX_PRINCIPAL = 1e9;
constexpr double MIN_CAP = 1.0;
constexpr double MAX_CAP = 1e9;
constexpr double MIN_POSITIVE_RATE = 0.01;
constexpr double MAX_RATE = 100.0;
constexpr int MAX_MONTHS = 360;
constexpr double RATE_DIVISOR = 1200.0;
constexpr size_t MAX_BODY = 4096;

struct Input {
    std::map<std::string, double> fields;
    std::string parse_error;
};
struct Output {
    int mode, payment_type, term_months;
    double annual_rate_percent, principal;
    double first_payment, last_payment, total_payment, overpayment;
    double max_monthly_payment;
    bool principal_capped;
};

// Accept a flat JSON object of numeric fields only.
inline Input parse(const std::string& body) {
    Input in;
    if (body.size() > MAX_BODY) {
        in.parse_error = "JSON body too large";
        return in;
    }
    const std::regex begin(R"(^[ \t\r\n]*\{[ \t\r\n]*)");
    const std::regex end(R"(^\}[ \t\r\n]*$)");
    const std::regex entry(
        R"rx(^"([a-z_]+)"[ \t\r\n]*:[ \t\r\n]*(-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)[ \t\r\n]*)rx");
    const std::regex comma(R"(^,[ \t\r\n]*)");
    std::smatch m;
    if (!std::regex_search(body, m, begin)) {
        in.parse_error = "Expected JSON object";
        return in;
    }
    std::string rest = m.suffix().str();
    if (std::regex_match(rest, end)) return in;
    while (true) {
        if (!std::regex_search(rest, m, entry)) {
            in.parse_error = "Expected numeric JSON field";
            return in;
        }
        const std::string key = m[1].str();
        std::istringstream number(m[2].str());
        number.imbue(std::locale::classic());
        double value = 0;
        if (!(number >> value) || !number.eof() || !std::isfinite(value)) {
            in.parse_error = "Invalid numeric value";
            return in;
        }
        if (!in.fields.emplace(key, value).second) {
            in.parse_error = "Duplicate field: " + key;
            return in;
        }
        rest = m.suffix().str();
        if (std::regex_match(rest, end)) return in;
        if (!std::regex_search(rest, m, comma)) {
            in.parse_error = "Expected comma or end of object";
            return in;
        }
        rest = m.suffix().str();
    }
}

inline double get(const Input& in, const std::string& key,
                  double fallback = std::numeric_limits<double>::quiet_NaN()) {
    const auto it = in.fields.find(key);
    return it == in.fields.end() ? fallback : it->second;
}

inline std::string validate(const Input& in) {
    if (!in.parse_error.empty()) return in.parse_error;
    const double mode = get(in, "mode", 1.0);
    const double type = get(in, "payment_type");
    const double rate = get(in, "annual_rate_percent");
    const double months = get(in, "term_months");
    if (mode != 1 && mode != 2) return "mode must be 1 or 2";
    if (type != 1 && type != 2) return "payment_type must be 1 or 2";
    if (!std::isfinite(rate) || rate < 0 || rate > MAX_RATE ||
        (rate > 0 && rate < MIN_POSITIVE_RATE))
        return "annual_rate_percent must be 0 or within [0.01,100]";
    if (!std::isfinite(months) || months < 1 || months > MAX_MONTHS ||
        std::floor(months) != months)
        return "term_months must be an integer within [1,360]";
    const std::string key = mode == 1 ? "principal" : "max_monthly_payment";
    const double amount = get(in, key);
    if (!std::isfinite(amount) ||
        amount < (mode == 1 ? MIN_PRINCIPAL : MIN_CAP) ||
        amount > (mode == 1 ? MAX_PRINCIPAL : MAX_CAP))
        return "Invalid amount: " + key;
    // The chosen mode requires exactly four data fields, plus optional mode.
    if (in.fields.size() != 4 + in.fields.count("mode"))
        return "Unexpected or incompatible field";
    return "";
}

inline double monthlyPaymentFactor(int type, double rate, int months) {
    if (type == 2) return 1.0 / months + rate;
    if (rate == 0) return 1.0 / months;
    return rate / (-std::expm1(-months * std::log1p(rate)));
}

// Direct calculation: principal and common parameters are already set.
inline Output calculateDirect(Output out) {
    const double r = out.annual_rate_percent / RATE_DIVISOR;
    const int n = out.term_months;
    const double k = monthlyPaymentFactor(out.payment_type, r, n);
    const double p = out.principal;
    out.first_payment = p * k;
    if (out.payment_type == 1) {
        out.last_payment = out.first_payment;
        out.total_payment = out.first_payment * n;
    } else {
        out.last_payment = p / n * (1 + r);
        out.total_payment = p + p * r * (n + 1) / 2;
    }
    out.overpayment = out.total_payment > p ? out.total_payment - p : 0;
    return out;
}

// Inverse calculation: find principal from the monthly payment constraint.
inline Output calculateInverse(Output out) {
    const double r = out.annual_rate_percent / RATE_DIVISOR;
    const double k = monthlyPaymentFactor(out.payment_type, r, out.term_months);
    out.principal = out.max_monthly_payment / k;
    if (out.principal > MAX_PRINCIPAL) {
        out.principal = MAX_PRINCIPAL;
        out.principal_capped = true;
    }
    return calculateDirect(out);
}

// Precondition: validate(in) returned an empty string.
inline Output calculate(const Input& in) {
    Output out{};
    out.mode = static_cast<int>(get(in, "mode", 1));
    out.payment_type = static_cast<int>(get(in, "payment_type"));
    out.term_months = static_cast<int>(get(in, "term_months"));
    out.annual_rate_percent = get(in, "annual_rate_percent");
    if (out.mode == 1) {
        out.principal = get(in, "principal");
        return calculateDirect(out);
    }
    out.max_monthly_payment = get(in, "max_monthly_payment");
    return calculateInverse(out);
}

inline std::string to_json(const Output& o) {
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << std::setprecision(15)
      << "{\"mode\":" << o.mode
      << ",\"payment_type\":" << o.payment_type
      << ",\"term_months\":" << o.term_months
      << ",\"annual_rate_percent\":" << o.annual_rate_percent
      << ",\"principal\":" << o.principal
      << ",\"first_payment\":" << o.first_payment
      << ",\"last_payment\":" << o.last_payment
      << ",\"total_payment\":" << o.total_payment
      << ",\"overpayment\":" << o.overpayment;
    if (o.mode == 2)
        s << ",\"max_monthly_payment\":" << o.max_monthly_payment
          << ",\"principal_capped\":" << (o.principal_capped ? "true" : "false");
    s << "}";
    return s.str();
}
} // namespace TaskVariant
