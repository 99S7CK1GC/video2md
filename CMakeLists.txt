cmake_minimum_required(VERSION 3.20)
project(reel2md VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(REEL2MD_ENABLE_WHISPER "Fetch and link whisper.cpp for local transcription" OFF)

find_package(CURL REQUIRED)
find_package(GTest REQUIRED)

add_library(reel2md_core
    src/cli.cpp
    src/process.cpp
    src/media.cpp
    src/transcriber.cpp
    src/summarizer.cpp
    src/markdown.cpp
)

target_include_directories(reel2md_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(reel2md_core
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
)

target_link_libraries(reel2md_core
    PUBLIC
        CURL::libcurl
)

if(REEL2MD_ENABLE_WHISPER)
    include(FetchContent)
    set(WHISPER_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(WHISPER_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(WHISPER_BUILD_SERVER OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        whisper_cpp
        GIT_REPOSITORY https://github.com/ggml-org/whisper.cpp.git
        GIT_TAG v1.7.5
        GIT_SHALLOW TRUE
    )
    FetchContent_MakeAvailable(whisper_cpp)
    target_link_libraries(reel2md_core PUBLIC whisper)
    target_compile_definitions(reel2md_core PUBLIC REEL2MD_HAS_WHISPER=1)
endif()

add_executable(reel2md src/main.cpp)
target_compile_options(reel2md PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_link_libraries(reel2md PRIVATE reel2md_core)

enable_testing()
add_executable(reel2md_tests tests/reel2md_test.cpp)
target_compile_options(reel2md_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_link_libraries(reel2md_tests PRIVATE reel2md_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(reel2md_tests)
