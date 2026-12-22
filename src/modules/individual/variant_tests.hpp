#pragma once
#include "variant_mine.hpp"
#include <vector>

namespace TaskVariant {
struct TestCase {
    const char* name;
    const char* body;
    double expected; // режим 1: YTM; режим 2: цена
    const char* expected_error;
};
struct TestResult {
    std::string name, expected, actual;
    bool passed;
};

inline std::vector<TestResult> runTests() {
    const TestCase cases[] = {
        {"Par", R"({"mode":1,"face_value":1000,"coupon_rate_percent":8,"payments_per_year":2,"periods":4,"purchase_price":1000})",8,""},
        {"Discount", R"({"mode":1,"face_value":1000,"coupon_rate_percent":8,"payments_per_year":2,"periods":4,"purchase_price":964.5404949583764})",10,""},
        {"Premium", R"({"mode":1,"face_value":1000,"coupon_rate_percent":8,"payments_per_year":2,"periods":4,"purchase_price":1056.4296131201471})",5,""},
        {"Zero coupon", R"({"mode":1,"face_value":1000,"coupon_rate_percent":0,"payments_per_year":1,"periods":2,"purchase_price":826.4462809917355})",10,""},
        {"Negative yield", R"({"mode":1,"face_value":1000,"coupon_rate_percent":0,"payments_per_year":1,"periods":1,"purchase_price":1111.1111111111111})",-10,""},
        {"Inverse price", R"({"mode":2,"face_value":1000,"coupon_rate_percent":8,"payments_per_year":2,"periods":4,"target_ytm_percent":10})",964.5404949583764,""},
        {"Zero yield", R"({"mode":2,"face_value":1000,"coupon_rate_percent":8,"payments_per_year":2,"periods":4,"target_ytm_percent":0})",1160,""},
        {"Min yield", R"({"mode":2,"face_value":1000,"coupon_rate_percent":0,"payments_per_year":1,"periods":1,"target_ytm_percent":-50})",2000,""},
        {"Max yield", R"({"mode":2,"face_value":1000,"coupon_rate_percent":0,"payments_per_year":1,"periods":1,"target_ytm_percent":100})",500,""},
        {"Max periods", R"({"mode":2,"face_value":1000,"coupon_rate_percent":12,"payments_per_year":12,"periods":120,"target_ytm_percent":0})",2200,""},
        {"Invalid mode", R"({"mode":3,"face_value":1000,"coupon_rate_percent":8,"payments_per_year":2,"periods":4,"purchase_price":1000})",0,"mode must be 1 or 2"},
        {"Zero face", R"({"mode":1,"face_value":0,"coupon_rate_percent":8,"payments_per_year":2,"periods":4,"purchase_price":1000})",0,"face_value must be in [0.01, 1000000000]"},
        {"Negative coupon", R"({"mode":1,"face_value":1000,"coupon_rate_percent":-1,"payments_per_year":2,"periods":4,"purchase_price":1000})",0,"coupon_rate_percent must be in [0, 100]"},
        {"Bad frequency", R"({"mode":1,"face_value":1000,"coupon_rate_percent":8,"payments_per_year":3,"periods":4,"purchase_price":1000})",0,"payments_per_year must be 1, 2, 4 or 12"},
        {"Fractional periods", R"({"mode":1,"face_value":1000,"coupon_rate_percent":8,"payments_per_year":2,"periods":1.5,"purchase_price":1000})",0,"periods must be an integer in [1, 120]"},
        {"Zero price", R"({"mode":1,"face_value":1000,"coupon_rate_percent":8,"payments_per_year":2,"periods":4,"purchase_price":0})",0,"purchase_price outside supported yield range [-50, 100]"},
        {"Missing price", R"({"mode":1,"face_value":1000,"coupon_rate_percent":8,"payments_per_year":2,"periods":4})",0,"Missing field: purchase_price"},
        {"Bad numeric type", R"({"mode":"1"})",0,"Expected a flat JSON object with numeric fields"},
        {"Duplicate field", R"({"mode":1,"mode":2})",0,"Duplicate field: mode"},
        {"Trailing characters", R"({"mode":1}x)",0,"Expected a flat JSON object with numeric fields"}
    };
    std::vector<TestResult> results;
    for (const auto& tc : cases) {
        const auto in = parse(tc.body);
        const auto error = validate(in);
        TestResult result{tc.name, tc.expected_error, error, false};
        if (std::string(tc.expected_error).empty()) {
            result.expected = std::to_string(tc.expected);
            if (error.empty()) {
                const auto out = calculate(in);
                const double actual = out.mode == 1 ? out.ytm_percent : out.bond_price;
                result.actual = std::to_string(actual);
                result.passed = std::abs(actual - tc.expected) <= 1e-6;
            }
        } else {
            result.passed = error == tc.expected_error;
        }
        results.push_back(result);
    }
    return results;
}
}
