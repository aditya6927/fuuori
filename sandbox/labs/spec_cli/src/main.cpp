#include "fuuori/config.hpp"
#include "fuuori/cli.hpp"
#include "fuuori/json_output.hpp"

#include <iostream>

int main(int argc, char* argv[]) {
    auto opts = fuuori::parse_args(argc, argv);

    if(!opts.has_value()) {
        std::cerr << "error: " << opts.error().message << '\n';
        std::cerr << "Try --help for usage information.\n";
        return 2;
    }

    if(opts->show_help) {
        std::cout << fuuori::usage_text() << '\n';
        return 0;
    }

    auto spec = fuuori::load_config_file(opts->config_path);

    if(!spec.has_value()) {
        const auto& error = spec.error();

        std::cerr << "error (line " << error.line << "): " << error.message << '\n';
        return 1;
    }

    if(opts->timeout_ms_override) {
        spec->timeout_ms = *opts->timeout_ms_override;
    }

    if(opts->memory_mb_override) {
        spec->memory_mb = *opts->memory_mb_override;
    }

    auto valid = fuuori::validate_spec(*spec);

    if(!valid.has_value()) {
        std::cerr << valid.error().message << '\n';
        return 1;
    }

    std::cout << fuuori::format_spec_json(*spec) << '\n';

    return 0;
}