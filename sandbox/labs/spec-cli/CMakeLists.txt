cmake_minimum_required(VERSION 3.25)
project(fuuori_spec LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(ENABLE_SANITIZERS "Enable AddressSanitizer and UndefinedBehaviorSanitizer" ON)

# Shared compiler and sanitizer options
add_library(fuuori_options INTERFACE)

target_compile_options(fuuori_options INTERFACE
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
)

if(ENABLE_SANITIZERS)
    target_compile_options(fuuori_options INTERFACE
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )

    target_link_options(fuuori_options INTERFACE
        -fsanitize=address,undefined
    )
endif()

# CLI executable
add_executable(fuuori-spec
    src/main.cpp
)

target_link_libraries(fuuori-spec PRIVATE fuuori_options)

# Tests
enable_testing()

add_executable(fuuori-spec-tests
    tests/spec_test.cpp
)

target_link_libraries(fuuori-spec-tests PRIVATE fuuori_options)

add_test(NAME spec_tests COMMAND fuuori-spec-tests)
