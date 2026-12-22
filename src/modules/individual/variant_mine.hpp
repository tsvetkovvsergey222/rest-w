#pragma once
#include <string>
#include <map>
#include <regex>
#include <sstream>
#include <locale>
#include <iomanip>
#include <cmath>

namespace TaskVariant {

inline constexpr double MIN_YTM = -50.0; // годовая ставка, %
inline constexpr double MAX_YTM = 100.0;
inline constexpr int MAX_PERIODS = 120;
inline constexpr int ITERATIONS = 100;

struct Input {
    std::map<std::string, double> values;
    std::string error;
};

struct Output {
    int mode;
    double bond_price;
    double ytm_percent;
    double coupon_payment;
};

// Разбор плоского объекта: фиксированные имена, только числа JSON.
inline Input parse(const std::string& body) {
    Input in{};
    in.error = "Expected a flat JSON object with numeric fields";
    if (body.size() > 4096) return in;
    static const std::regex start(R"rx([ \t\r\n]*\{[ \t\r\n]*)rx");
    static const std::regex field(
        R"rx([ \t\r\n]*"([a-z_]+)"[ \t\r\n]*:[ \t\r\n]*(-?(?:0|[1-9][0-9]*)(?:\.[0-9]+)?(?:[eE][+-]?[0-9]+)?)[ \t\r\n]*([,}]))rx");
    static const std::regex end(R"rx([ \t\r\n]*)rx");
    auto pos = body.cbegin();
    std::smatch match;
    if (!std::regex_search(pos, body.cend(), match, start,
                           std::regex_constants::match_continuous)) return in;
    pos = match[0].second;
    if (pos != body.cend() && *pos == '}') {
        ++pos;
    } else {
        for (;;) {
            if (!std::regex_search(pos, body.cend(), match, field,
                                   std::regex_constants::match_continuous)) return in;
            const std::string key = match[1].str();
            if (in.values.count(key)) {
                in.error = "Duplicate field: " + key;
                return in;
            }
            // Классическая локаль: десятичный разделитель — точка.
            std::istringstream number(match[2].str());
            number.imbue(std::locale::classic());
            double value = 0;
            number >> value;
            if (!number || !number.eof() || !std::isfinite(value)) {
                in.error = "Number out of range: " + key;
                return in;
            }
            in.values[key] = value;
            pos = match[0].second;
            if (match[3].str() == "}") break;
        }
    }
    if (std::regex_match(pos, body.cend(), end)) in.error.clear();
    return in;
}

// Приведенная стоимость всех будущих денежных потоков.
inline double bondPrice(double face, double coupon, int frequency,
                        int periods, double ytmPercent) {
    const double factor = 1.0 / (1.0 + ytmPercent / 100.0 / frequency);
    double discount = 1.0, price = 0.0;
    for (int k = 1; k <= periods; ++k) {
        discount *= factor;
        price += coupon * discount;
    }
    return price + face * discount;
}

// Валидация всех обязательных полей, диапазонов и области решения.
inline std::string validate(const Input& in) {
    if (!in.error.empty()) return in.error;
    const auto& v = in.values;
    for (const char* key : {"mode", "face_value", "coupon_rate_percent",
                            "payments_per_year", "periods"}) {
        if (!v.count(key)) return std::string("Missing field: ") + key;
    }
    const double mode = v.at("mode");
    if (mode != 1 && mode != 2) return "mode must be 1 or 2";
    const std::string required = mode == 1 ? "purchase_price" : "target_ytm_percent";
    if (!v.count(required)) return "Missing field: " + required;
    if (v.size() != 6) return "Unexpected field";
    const double face = v.at("face_value"), rate = v.at("coupon_rate_percent");
    const double m = v.at("payments_per_year"), n = v.at("periods");
    if (face < 0.01 || face > 1e9) return "face_value must be in [0.01, 1000000000]";
    if (rate < 0 || rate > 100) return "coupon_rate_percent must be in [0, 100]";
    if (m != 1 && m != 2 && m != 4 && m != 12) return "payments_per_year must be 1, 2, 4 or 12";
    if (n < 1 || n > MAX_PERIODS || std::floor(n) != n) return "periods must be an integer in [1, 120]";
    const double value = v.at(required);
    if (mode == 2) {
        if (value < MIN_YTM || value > MAX_YTM) return "target_ytm_percent must be in [-50, 100]";
    } else {
        const double coupon = face * rate / 100.0 / m;
        if (value < bondPrice(face, coupon, int(m), int(n), MAX_YTM) ||
            value > bondPrice(face, coupon, int(m), int(n), MIN_YTM))
            return "purchase_price outside supported yield range [-50, 100]";
    }
    return "";
}

// Нахождение номинальной YTM методом половинного деления.
inline double solveYtm(double face, double coupon, int m, int n, double price) {
    double low = MIN_YTM, high = MAX_YTM;
    for (int i = 0; i < ITERATIONS; ++i) {
        double mid = (low + high) / 2.0;
        if (bondPrice(face, coupon, m, n, mid) > price)
            low = mid;
        else
            high = mid;
    }
    return (low + high) / 2.0;
}

// Вызывается только после успешной validate().
inline Output calculate(const Input& in) {
    const auto& v = in.values;
    const int mode = int(v.at("mode")), m = int(v.at("payments_per_year"));
    const int n = int(v.at("periods"));
    const double face = v.at("face_value");
    const double coupon = face * v.at("coupon_rate_percent") / 100.0 / m;
    Output out{mode, 0, 0, coupon};
    if (mode == 2) {
        out.ytm_percent = v.at("target_ytm_percent");
        out.bond_price = bondPrice(face, coupon, m, n, out.ytm_percent);
    } else {
        out.bond_price = v.at("purchase_price");
        out.ytm_percent = solveYtm(face, coupon, m, n, out.bond_price);
    }
    return out;
}

inline std::string to_json(const Output& out) {
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s << std::setprecision(17)
      << "{\"mode\":" << out.mode
      << ",\"bond_price\":" << out.bond_price
      << ",\"ytm_percent\":" << out.ytm_percent
      << ",\"coupon_payment\":" << out.coupon_payment << "}";
    return s.str();
}

} // namespace TaskVariant
