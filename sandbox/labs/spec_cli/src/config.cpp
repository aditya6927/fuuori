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

    bool is_valid_utf8(std::string_view input) {
        std::size_t n = input.size();

        for(std::size_t i = 0; i < n; i++) {
            const auto byte = static_cast<std::uint8_t>(input[i]);

            //ascii U+0000 to U+007F
            if(byte <= 0x7F) {
                i++;
                continue;
            }

            // two-byte sequence:
            // leading byte: C2-DF
            if(byte >= 0xC2 && byte <= 0xDF) {
                if(i + 1 == n) return false;

                const auto b1 = static_cast<std::uint8_t>(input[i + 1]);
                if((b1 & 0xC0) != 0x80) return false;

                i += 2;
                continue;
            }

            // Three-byte sequence:
            // Leading byte: E0-EF
            if (byte >= 0xE0 && byte <= 0xEF) {
                if (i + 2 >= input.size()) {
                    return false;
                }

                const auto b1 = static_cast<std::uint8_t>(input[i + 1]);
                const auto b2 = static_cast<std::uint8_t>(input[i + 2]);

                // Both bytes must be continuation bytes.
                if ((b1 & 0xC0) != 0x80 ||
                    (b2 & 0xC0) != 0x80) {
                    return false;
                }

                // Reject overlong encodings.
                if (byte == 0xE0 && b1 < 0xA0) {
                    return false;
                }

                // Reject UTF-16 surrogate range U+D800-U+DFFF.
                if (byte == 0xED && b1 >= 0xA0) {
                    return false;
                }

                i += 3;
                continue;
            }

            // Four-byte sequence:
            // Leading byte: F0-F4
            if (byte >= 0xF0 && byte <= 0xF4) {
                if (i + 3 >= input.size()) {
                    return false;
                }

                const auto b1 = static_cast<std::uint8_t>(input[i + 1]);
                const auto b2 = static_cast<std::uint8_t>(input[i + 2]);
                const auto b3 = static_cast<std::uint8_t>(input[i + 3]);

                if ((b1 & 0xC0) != 0x80 ||
                    (b2 & 0xC0) != 0x80 ||
                    (b3 & 0xC0) != 0x80) {
                    return false;
                }

                // Reject overlong encodings.
                if (byte == 0xF0 && b1 < 0x90) {
                    return false;
                }

                // Reject code points beyond U+10FFFF.
                if (byte == 0xF4 && b1 > 0x8F) {
                    return false;
                }

                i += 4;
                continue;
            }

            // Invalid leading byte:
            // Includes continuation bytes, C0-C1, and F5-FF.
            return false;
        }

        return true;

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
    constexpr std::size_t max_size = 64 * 1024;

    // Check that the path refers to a regular file.
    std::error_code ec;
    const bool regular = std::filesystem::is_regular_file(path, ec);

    if (ec) {
        return std::unexpected(ConfigError{0, "cannot inspect config file '"
                                               + path.string()
                                               + "': "
                                               + ec.message()});
    }

    if(!regular) {
        return std::unexpected(ConfigError{0, "config path is not a regular file: "
                                               + path.string()});
    }

    std::ifstream file(path, std::ios::binary);

    if(!file) {
        return std::unexpected(ConfigError{0, "cannot open config file: " + path.string()});
    }

    // Read at most max_size + 1 bytes.
    std::string content(max_size + 1, '\0');

    file.read(content.data(), static_cast<std::streamsize>(content.size()));

    const auto bytes_read = file.gcount();

    if(file.bad()) {
        return std::unexpected(ConfigError{0, "error reading config file: " + path.string()});
    }

    // If we managed to read max_size + 1 bytes, the file is too large
    if(bytes_read > static_cast<std::streamsize>(max_size)) {
        return std::unexpected(ConfigError{0, "config file exceeds maximum size of 64 KiB"});
    }

    content.resize(static_cast<std::size_t>(bytes_read));

    return parse_config_text(content);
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

    if(spec.source_path.find('\0') != std::string::npos) {
        return std::unexpected(ConfigError{0, "source_path cannot contain NUL bytes"});
    }

    if(!is_valid_utf8(spec.source_path)) {
        return std::unexpected(ConfigError{0, "invalid utf8 in source_path"});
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