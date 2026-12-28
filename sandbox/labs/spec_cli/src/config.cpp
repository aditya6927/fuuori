#include "fuuori/config.hpp"

#include <charconv>
#include <fstream>
#include <sstream>
#include <unordered_set>
#include <expected>

namespace fuuori {

namespace {

    std::string_view trim(std::string_view str) {
        auto start = str.find_first_not_of(" \t\n\r");
        if (start == std::string_view::npos) {
            return {};
        }
        auto end = str.find_last_not_of(" \t\n\r");
        return str.substr(start, end - start + 1);
    }

    std::expected<std::int64_t, ConfigError> parse_non_negative_int64(std::string_view str, std::size_t line) {
        std::int64_t value = 0;

        const char* first = str.data();
        const char* last = str.data() + str.size();

        auto [ptr, ec] = std::from_chars(first, last, value);

        bool reject = ec != std::errc() ||
                      ptr != last ||
                      value < 0;

        if(reject) {
            return std::unexpected(ConfigError{line, "Expected a non-negative integer"});
        }
        return value;
    }
}

std::expected<ExecutionSpec, ConfigError> parse_config_text(std::string_view text) {
    std::size_t line_number = 0;

    ExecutionSpec spec;

    std::istringstream stream{std::string(text)};

    std::unordered_set<std::string> keys;

    std::string line;

    while(std::getline(stream, line)) {
        line_number++;

        std::string_view currLine = trim(line);

        if(currLine.empty() || currLine[0] == '#') {
            continue;
        }

        const auto eq_pos = currLine.find('=');

        if(eq_pos == std::string_view::npos) {
            return std::unexpected(ConfigError{line_number, "Expected key=value format"});
        }

        std::string key{trim(currLine.substr(0, eq_pos))};
        std::string val{trim(currLine.substr(eq_pos + 1))};

        if(!keys.insert(key).second) {
            return std::unexpected(ConfigError{line_number, "Duplicate key: " + key});
        }

        if(key == "language") {
            spec.language = val;
        }
        else if(key == "source_path") {
            spec.source_path = val;
        }
        else if(key == "timeout_ms") {
            auto parsed = parse_non_negative_int64(val, line_number);
            if(!parsed) return std::unexpected(parsed.error());

            spec.timeout_ms = parsed.value();
        }
        else if(key == "memory_mb") {
            auto parsed = parse_non_negative_int64(val, line_number);
            if(!parsed) return std::unexpected(parsed.error());

            spec.memory_mb = parsed.value();
        }
        else if(key == "max_output_bytes") {
            auto parsed = parse_non_negative_int64(val, line_number);
            if(!parsed) return std::unexpected(parsed.error());

            spec.max_output_bytes = parsed.value();
        }
        else {
            return std::unexpected(ConfigError{line_number, "Unknown key: " + key});
        }
    }

    return std::expected<ExecutionSpec, ConfigError>(spec);
}

std::expected<ExecutionSpec, ConfigError> load_config_file(const std::filesystem::path& path) {
    std::ifstream file(path);

    if(!file) {
        return std::unexpected(ConfigError{0, "cannot open config file: " + path.string()});
    }
    
    std::ostringstream buffer;
    buffer << file.rdbuf();

    if(file.bad()) {
        return std::unexpected(ConfigError{0, "error reading config file: " + path.string()});
    }

    return parse_config_text(buffer.str());
}

std::expected<void, ConfigError> validate_spec(const ExecutionSpec& spec) {
    if(spec.language != "cpp23") {
        return std::unexpected(
            ConfigError{0, "Unsupported language: " + spec.language});
    }

    if(spec.source_path.empty()) {
        return std::unexpected(
            ConfigError{0, "source_path cannot be empty"});
    }

    if(spec.timeout_ms < kTimeoutMs.Min || spec.timeout_ms > kTimeoutMs.Max) {
        return std::unexpected(
            ConfigError{0, "timeout_ms must be between "
                            + std::to_string(kTimeoutMs.Min)
                            + " and "
                            + std::to_string(kTimeoutMs.Max)});
    }

    if(spec.memory_mb < kMemoryMb.Min || spec.memory_mb > kMemoryMb.Max) {
        return std::unexpected(
            ConfigError{0, "memory_mb must be between "
                            + std::to_string(kMemoryMb.Min)
                            + " and "
                            + std::to_string(kMemoryMb.Max)});
    }

    if(spec.max_output_bytes < kOutputBytes.Min || spec.max_output_bytes > kOutputBytes.Max) {
        return std::unexpected(
            ConfigError{0, "max_output_bytes must be between "
                            + std::to_string(kOutputBytes.Min)
                            + " and "
                            + std::to_string(kOutputBytes.Max)});
    }

    return {};
}

}