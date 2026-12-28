#include "fuuori/config.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>
#include <string>

namespace {

int failures = 0;

void expect(bool condition, std::string_view msg, int line) {
    if (!condition) {
        std::cerr << "FAIL (line " << line << "): " << msg << '\n';
        ++failures;
    }
}

#define EXPECT(cond) expect((cond), #cond, __LINE__)

void expect_valid(const fuuori::ExecutionSpec& spec) {
    EXPECT(spec.language == "cpp23");
    EXPECT(spec.source_path == "/tmp/solution.cpp");
    EXPECT(spec.timeout_ms == 2000);
    EXPECT(spec.memory_mb == 256);
    EXPECT(spec.max_output_bytes == 65536);
}

void test_valid_config_with_comments_and_whitespace() {
    constexpr std::string_view input = R"(
        # Leading comment
        language   =   cpp23
        source_path = /tmp/solution.cpp

        timeout_ms = 2000
        memory_mb = 256
        max_output_bytes = 65536
    )";

    auto res = fuuori::parse_config_text(input);

    EXPECT(res.has_value());
    if (!res) return;

    expect_valid(*res);
}

void test_crlf_line_endings() {
    constexpr std::string_view input = "language=cpp23\r\nsource_path=/tmp/solution.cpp\r\ntimeout_ms=2000\r\nmemory_mb=256\r\nmax_output_bytes=65536\r\n";

    auto res = fuuori::parse_config_text(input);

    EXPECT(res.has_value());
    if (!res) return;

    expect_valid(*res);
}

void test_malformed_lines() {
    constexpr std::string_view input = R"(
        # Leading comment
        language   =   cpp23
        source_path /tmp/solution.cpp

        timeout_ms = 2000
        memory_mb = 256
        max_output_bytes = 65536
    )";

    auto res = fuuori::parse_config_text(input);

    EXPECT(!res.has_value());
    if(res) return;

    EXPECT(res.error().line == 4);
}

void test_unknown_key() {
    constexpr std::string_view input = R"(
        # Leading comment
        language   =   cpp23
        unknown_key = /tmp/solution.cpp

        timeout_ms = 2000
        memory_mb = 256
        max_output_bytes = 65536
    )";

    auto res = fuuori::parse_config_text(input);

    EXPECT(!res.has_value());
    if(res) return;

    EXPECT(res.error().line == 4);
}

void test_duplicate_key() {
    constexpr std::string_view input = R"(
        # Leading comment
        language   =   cpp23
        language = /tmp/solution.cpp

        timeout_ms = 2000
        memory_mb = 256
        max_output_bytes = 65536
    )";

    auto res = fuuori::parse_config_text(input);

    EXPECT(!res.has_value());
    if(res) return;

    EXPECT(res.error().line == 4);
}

void test_invalid_integers() {
    constexpr std::string_view input = R"(
        # Leading comment
        language   =   cpp23
        source_path = /tmp/solution.cpp

        memory_mb = 256
        max_output_bytes = 65536
        timeout_ms = )";

    constexpr std::string_view bad_values[] = {
        "two_thousand",
        "12abc",
        "",
        "-5",
        "99999999999999999999999999",
    };

    for(const auto& bad: bad_values) {
        std::string bad_input = std::string(input) + std::string(bad);

        auto res = fuuori::parse_config_text(bad_input);
        expect(!res.has_value(), bad, __LINE__);
        if (res) continue;
        EXPECT(res.error().line == 8);
    }
}

void test_missing_file() {
    auto res = fuuori::load_config_file("nonexistent_file.txt");

    EXPECT(!res.has_value());
    if(res) return;

    EXPECT(res.error().line == 0);
}

}  // namespace
int main() {
    test_valid_config_with_comments_and_whitespace();
    test_crlf_line_endings();
    test_malformed_lines();
    test_unknown_key();
    test_duplicate_key();
    test_invalid_integers();
    test_missing_file();

    if (failures > 0) {
        std::cerr << failures << " tests failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "All tests passed\n";
    return EXIT_SUCCESS;
}