#pragma once

#include "fuuori/config.hpp"

#include <string>
#include <string_view>

namespace fuuori {

/*
escapes a raw string for safe placement inside JSON quotes (without outer quotes)
example:
    hello                   ->	hello
    hello "world"           ->  hello + \"world\"
    line1 + newline + line2 ->	line1\nline2
    C:\temp                 ->	C:\\temp
    Tab character           ->	\t
*/
[[nodiscard]]std::string escape_json_string(std::string_view input);


// serializes a resolved ExecutionSpec into a formatted JSON object
[[nodiscard]]std::string format_spec_json(const ExecutionSpec& spec);

}