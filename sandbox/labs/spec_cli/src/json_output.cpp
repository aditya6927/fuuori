#include "fuuori/json_output.hpp"

namespace fuuori {

std::string escape_json_string(std::string_view input) {
    constexpr char kHex[] = "0123456789abcdef";
    std::string esc;

    for(char ch: input) switch (ch) {
        case '"': esc += "\\\""; break;
        case '\\': esc += "\\\\"; break;
        case '\b': esc += "\\b"; break;
        case '\f': esc += "\\f"; break;
        case '\n': esc += "\\n"; break;
        case '\r': esc += "\\r"; break;
        case '\t': esc += "\\t"; break;
        default: {
            const auto byte = static_cast<unsigned char>(ch);
            if(byte < 0x20) {
                esc += "\\u00";
                esc += kHex[byte >> 4];
                esc += kHex[byte & 0x0F];
            }
            else {
                esc += ch;
            }
            break;
        }
    }

    return esc;
}

std::string format_spec_json(const ExecutionSpec& spec) {
    std::string lang = "\"language\": \"" +  escape_json_string(spec.language) +  "\",\n";
    std::string path = "\"source_path\": \"" +  escape_json_string(spec.source_path) +  "\",\n";
    std::string time = "\"timeout_ms\": " +  std::to_string(spec.timeout_ms) +  ",\n";
    std::string memo = "\"memory_mb\": " +  std::to_string(spec.memory_mb) +  ",\n";
    std::string byte = "\"max_output_bytes\": " +  std::to_string(spec.max_output_bytes) +  "\n";
    return "{\n" + lang + path + time + memo + byte + "}";
}

}