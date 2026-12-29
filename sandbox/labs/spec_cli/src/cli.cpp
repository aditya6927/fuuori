#include "fuuori/cli.hpp"

#include <charconv>
#include <vector>
#include <system_error>
#include <unordered_set>
#include <string>
#include <string_view>

namespace fuuori {

namespace {
    std::expected<std::int64_t, CliError> parse_int64_flag(std::string_view flag, std::string_view raw) {
        std::int64_t value = 0;

        const char* first = raw.data();
        const char* last = raw.data() + raw.size();

        auto [ptr, ec] = std::from_chars(first, last, value);

        if(ec != std::errc{} || ptr != last) {
            return std::unexpected(CliError{"Invalid integer for "
                                            + std::string(flag)
                                            + ": "
                                            + std::string(raw)});
        }

        return value;
    }
}

std::expected<CliOptions, CliError> parse_args(std::span<const std::string_view> args) {
    std::size_t n = args.size();

    CliOptions opts;

    std::unordered_set<std::string_view> done;

    for(std::size_t i = 1; i < n; i++) {
        const std::string_view arg = args[i];

        if(arg == "--help" || arg == "-h") {
            opts.show_help = true;
            return opts;
        }

        if(!done.insert(arg).second) {
            return std::unexpected(CliError{"argument " + std::string(arg) + " is only assignable once"});
        }

        if(arg == "--config") {
            if(i + 1 == n || args[i + 1].empty()) {
                return std::unexpected(CliError{"Missing value for " + std::string(arg)});
            }

            opts.config_path = args[++i];
        }
        else if(arg == "--timeout-ms") {
            if(i + 1 == n || args[i + 1].empty()) {
                return std::unexpected(CliError{"Missing value for " + std::string(arg)});
            }

            auto parsed = parse_int64_flag(arg, args[++i]);
            if(!parsed) return std::unexpected(parsed.error());

            opts.timeout_ms_override = *parsed;
        }
        else if(arg == "--memory-mb") {
            if(i + 1 == n || args[i + 1].empty()) {
                return std::unexpected(CliError{"Missing value for " + std::string(arg)});
            }

            auto parsed = parse_int64_flag(arg, args[++i]);
            if(!parsed) return std::unexpected(parsed.error());

            opts.memory_mb_override = *parsed;
        }
        else {
            return std::unexpected(CliError{"Invalid argument: " + std::string(arg)});
        }
    }

    if(opts.config_path.empty()) {
        return std::unexpected(CliError{"Missing required option: --config <path>"});
    }

    return opts;
}

std::expected<CliOptions, CliError> parse_args(int argc, const char* const* argv) {
    if (argc <= 0 || argv == nullptr) {
        return std::unexpected(CliError{"Invalid argument vector"});
    }

    std::vector<std::string_view> args;
    args.reserve(static_cast<std::size_t>(argc));
    for (int i = 0; i < argc; ++i) {
        args.emplace_back(argv[i] != nullptr ? argv[i] : "");
    }

    return parse_args(args);
}

std::string_view usage_text() {
    return "Usage: fuuori-spec --config <path> [--timeout-ms <int>] [--memory-mb <int>]\n"
           "Options:\n"
           "  --config <path>       Path to execution spec config file (required)\n"
           "  --timeout-ms <int>    Override timeout_ms from config file\n"
           "  --memory-mb <int>     Override memory_mb from config file\n"
           "  -h, --help            Show this help message and exit\n";
}

}