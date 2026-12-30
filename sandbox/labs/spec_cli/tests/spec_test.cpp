#include "fuuori/config.hpp"
#include "fuuori/cli.hpp"
#include "fuuori/json_output.hpp"

#include <cstdlib>
#include <iostream>
#include <string_view>
#include <string>

namespace {

int failures = 0;

void expect(bool condition, std::string_view msg, int line) {
    if(!condition) {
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
    if(!res) return;

    expect_valid(*res);
}

void test_crlf_line_endings() {
    constexpr std::string_view input = "language=cpp23\r\nsource_path=/tmp/solution.cpp\r\ntimeout_ms=2000\r\nmemory_mb=256\r\nmax_output_bytes=65536\r\n";

    auto res = fuuori::parse_config_text(input);

    EXPECT(res.has_value());
    if(!res) return;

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
        if(res) continue;
        EXPECT(res.error().line == 8);
    }
}

void test_directory_as_config_file() {
    const auto path = std::filesystem::temp_directory_path();

    auto res = fuuori::load_config_file(path);

    EXPECT(!res.has_value());
    if (res) return;

    EXPECT(res.error().line == 0);
}

void test_missing_file() {
    auto res = fuuori::load_config_file("nonexistent_file.txt");

    EXPECT(!res.has_value());
    if(res) return;

    EXPECT(res.error().line == 0);
}

// validation of input
fuuori::ExecutionSpec valid_spec() {
    return {
        .language = "cpp23",
        .source_path = "😀/hello世界",
        .timeout_ms = 2000,
        .memory_mb = 256,
        .max_output_bytes = 65536
    };
}

fuuori::ExecutionSpec invalid_spec() {
    return {
        .language = "python",
        .source_path = "\xC0\xAF",
        .timeout_ms = 60001,
        .memory_mb = 4097,
        .max_output_bytes = 10 * 1024 * 1024 + 1
    };
}

void test_invalid_spec() {
    auto V = valid_spec();
    auto I = invalid_spec();

    auto res = fuuori::validate_spec(V);
    EXPECT(res.has_value());

    std::swap(V.timeout_ms, I.timeout_ms);
    res = fuuori::validate_spec(V);
    std::swap(V.timeout_ms, I.timeout_ms);
    EXPECT(!res.has_value());

    std::swap(V.memory_mb, I.memory_mb);
    res = fuuori::validate_spec(V);
    std::swap(V.memory_mb, I.memory_mb);
    EXPECT(!res.has_value());
    
    std::swap(V.max_output_bytes, I.max_output_bytes);
    res = fuuori::validate_spec(V);
    std::swap(V.max_output_bytes, I.max_output_bytes);
    EXPECT(!res.has_value());

    std::swap(V.language, I.language);
    res = fuuori::validate_spec(V);
    std::swap(V.language, I.language);
    EXPECT(!res.has_value());

    std::swap(V.source_path, I.source_path);
    res = fuuori::validate_spec(V);
    std::swap(V.source_path, I.source_path);
    EXPECT(!res.has_value());
}


// cli test
void test_cli() {
    constexpr std::string_view args1[] = {
        "fuuori-spec",
        "--help",
        "--bogus"
    };
    auto res = fuuori::parse_args(args1);
    EXPECT(res.has_value());
    EXPECT(res->show_help);

    constexpr std::string_view args2[] = {
        "fuuori-spec",
        "--bogus",
        "--help"
    };
    res = fuuori::parse_args(args2);
    EXPECT(!res.has_value());

    constexpr std::string_view args3[] = {
        "fuuori-spec",
        "--config",
        ""
    };
    res = fuuori::parse_args(args3);
    EXPECT(!res.has_value());

    constexpr std::string_view args4[] = {
        "fuuori-spec",
        "--config"
    };
    res = fuuori::parse_args(args4);
    EXPECT(!res.has_value());

    constexpr std::string_view args5[] = {
        "fuuori-spec"
    };
    res = fuuori::parse_args(args5);
    EXPECT(!res.has_value());

    constexpr std::string_view args6[] = {
        "fuuori-spec",
        "--config", "a.conf",
        "--timeout-ms", "-1"
    };
    res = fuuori::parse_args(args6);
    EXPECT(res.has_value());

    constexpr std::string_view args7[] = {
        "fuuori-spec",
        "--config", "a.conf", "--config", "b.conf"
    };
    res = fuuori::parse_args(args7);
    EXPECT(!res.has_value());

    constexpr std::string_view args8[] = {
        "fuuori-spec",
        "--config", "a.conf",
        "--timeout-ms", "12abc"
    };
    res = fuuori::parse_args(args8);
    EXPECT(!res.has_value());

    constexpr std::string_view args9[] = {
        "fuuori-spec",
        "--config", "a.conf",
        "--timeout-ms", "999999999999999999999999999"
    };
    res = fuuori::parse_args(args9);
    EXPECT(!res.has_value());
}

void test_cli_override_flow() {
    constexpr std::string_view config = R"(
        language = cpp23
        source_path = /tmp/solution.cpp
        timeout_ms = 2000
        memory_mb = 256
        max_output_bytes = 65536
    )";

    auto spec = fuuori::parse_config_text(config);

    EXPECT(spec.has_value());
    if(!spec) return;

    constexpr std::string_view args[] = {
        "fuuori-spec",
        "--config", "test.conf",
        "--timeout-ms", "5000",
        "--memory-mb", "512"
    };

    auto options = fuuori::parse_args(args);

    EXPECT(options.has_value());
    if(!options) return;

    if(options->timeout_ms_override) {
        spec->timeout_ms = *options->timeout_ms_override;
    }

    if (options->memory_mb_override) {
        spec->memory_mb = *options->memory_mb_override;
    }

    auto validation = fuuori::validate_spec(*spec);

    EXPECT(validation.has_value());
    EXPECT(spec->timeout_ms == 5000);
    EXPECT(spec->memory_mb == 512);


    // out-of-range override: CLI parsing succeeds, validation rejects it.
    constexpr std::string_view bad_args[] = {
        "fuuori-spec",
        "--config", "test.conf",
        "--memory-mb", "99999"
    };

    auto bad_options = fuuori::parse_args(bad_args);
    EXPECT(bad_options.has_value());
    if (!bad_options) return;

    auto bad_spec = fuuori::parse_config_text(config);
    EXPECT(bad_spec.has_value());
    if (!bad_spec) return;

    if (bad_options->memory_mb_override) {
        bad_spec->memory_mb = *bad_options->memory_mb_override;
    }

    auto bad_validation = fuuori::validate_spec(*bad_spec);
    EXPECT(!bad_validation.has_value());
}

// json tests
void test_escape_json_string() {
    EXPECT(fuuori::escape_json_string(R"(say "hello")") == R"(say \"hello\")");
    EXPECT(fuuori::escape_json_string(R"(C:\temp\main.cpp)") == R"(C:\\temp\\main.cpp)");
    EXPECT(fuuori::escape_json_string("line1\nline2\tend") == R"(line1\nline2\tend)");

    const std::string control_input = std::string(1, '\x01');
    EXPECT(fuuori::escape_json_string(control_input) == R"(\u0001)");
}

void test_format_spec_json() {
    fuuori::ExecutionSpec spec = valid_spec();

    spec.source_path = R"(C:\tmp\"weird"\main.cpp)";

    const std::string json = fuuori::format_spec_json(spec);

    const std::string expected = R"(C:\\tmp\\\"weird\"\\main.cpp)";

    EXPECT(json.find(expected) != std::string::npos);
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
    test_directory_as_config_file();
    test_invalid_spec();
    test_cli();
    test_cli_override_flow();
    test_escape_json_string();
    test_format_spec_json();

    if(failures > 0) {
        std::cerr << failures << " tests failed\n";
        return EXIT_FAILURE;
    }

    std::cout << "All tests passed\n";
    return EXIT_SUCCESS;
}