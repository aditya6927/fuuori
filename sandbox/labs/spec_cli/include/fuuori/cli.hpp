#pragma once

#include <cstdint>
#include <expected>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace fuuori {

struct CliOptions {
    bool show_help = false;
    std::filesystem::path config_path;
    std::optional<std::int64_t> timeout_ms_override;
    std::optional<std::int64_t> memory_mb_override;
};

struct CliError {
    std::string message;
};


// accepts raw main arguments directly
[[nodiscard]]std::expected<CliOptions, CliError> parse_args(
    int argc,
    const char* const* argv // a c-style array each element is a constant pointer to constant characters
);

// overload that makes unit testing clean without raw c arrays
[[nodiscard]]std::expected<CliOptions, CliError> parse_args(std::span<const std::string_view> args);

[[nodiscard]]std::string_view usage_text();
}