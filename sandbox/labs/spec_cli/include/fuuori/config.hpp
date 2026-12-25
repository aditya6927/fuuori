#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <filesystem>
#include <string>
#include <string_view>

namespace fuuori {

struct ExecutionSpec {
    std::string language;
    std::string source_path;
    std::int64_t timeout_ms = 0;
    std::int64_t memory_mb = 0;
    std::int64_t max_output_bytes = 0;
};

struct ConfigError {
    std::size_t line = 0;   // 0 means file-level error (not tied to a specific line)
    std::string message;
};

// Pure in-memory parser (easy to unit-test without touching disk)
[[nodiscard]]std::expected<ExecutionSpec, ConfigError> parse_config_text(std::string_view text);

// Reads the file from disk and delegates to parse_config_text()
[[nodiscard]]std::expected<ExecutionSpec, ConfigError> parse_config_file(const std::filesystem::path& path);

}