cmake_minimum_required(VERSION 3.28)
project(fuuori_spec LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(FUUORI_ENABLE_SANITIZERS
    "Enable AddressSanitizer and UndefinedBehaviorSanitizer"
    OFF
)

if(FUUORI_ENABLE_SANITIZERS)
    if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
        add_compile_options(
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
        )
        add_link_options(
            -fsanitize=address,undefined
        )
    else()
        message(FATAL_ERROR "Sanitizers are not supported by this compiler")
    endif()
endif()

# Shared compile/link settings applied to every target in this lab
add_library(fuuori_warnings INTERFACE)
target_compile_options(fuuori_warnings INTERFACE
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion

    # Debug-only compiler options
    $<$<CONFIG:Debug>:-g>
    $<$<CONFIG:Debug>:-O0>

    # AddressSanitizer and UndefinedBehaviorSanitizer
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>
    $<$<CONFIG:Debug>:-fno-omit-frame-pointer>
)

# Sanitizer runtime must also be linked into executables
target_link_options(fuuori_warnings INTERFACE
    $<$<CONFIG:Debug>:-fsanitize=address,undefined>
)

# Shared core library used by both the CLI and unit tests
add_library(fuuori_spec_lib STATIC
    src/config.cpp
    src/cli.cpp
    src/json_output.cpp
)
target_include_directories(fuuori_spec_lib PUBLIC include)
target_link_libraries(fuuori_spec_lib PUBLIC fuuori_warnings)

# CLI executable
add_executable(fuuori-spec
    src/main.cpp
)
target_link_libraries(fuuori-spec PRIVATE fuuori_spec_lib)

# Automated test executable
enable_testing()
add_executable(spec_test
    tests/spec_test.cpp
)
target_link_libraries(spec_test PRIVATE fuuori_spec_lib)

add_test(NAME spec_unit_tests COMMAND spec_test)

