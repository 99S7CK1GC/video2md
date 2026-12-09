cmake_minimum_required(VERSION 3.20)
project(video2md VERSION 1.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(VIDEO2MD_ENABLE_WHISPER "Fetch and link whisper.cpp for local transcription" OFF)

find_package(CURL REQUIRED)
find_package(GTest REQUIRED)

add_library(video2md_core
    src/cli.cpp
    src/process.cpp
    src/media.cpp
    src/transcriber.cpp
    src/summarizer.cpp
    src/markdown.cpp
)

target_include_directories(video2md_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(video2md_core
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Werror
)

target_compile_definitions(video2md_core
    PUBLIC
        VIDEO2MD_VERSION="${PROJECT_VERSION}"
)

target_link_libraries(video2md_core
    PUBLIC
        CURL::libcurl
)

if(VIDEO2MD_ENABLE_WHISPER)
    include(FetchContent)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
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
    target_link_libraries(video2md_core PUBLIC whisper)
    target_compile_definitions(video2md_core PUBLIC VIDEO2MD_HAS_WHISPER=1)
endif()

add_executable(video2md src/main.cpp)
target_compile_options(video2md PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_link_libraries(video2md PRIVATE video2md_core)

include(GNUInstallDirs)
install(TARGETS video2md RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

enable_testing()
add_executable(video2md_tests tests/video2md_test.cpp)
target_compile_options(video2md_tests PRIVATE -Wall -Wextra -Wpedantic -Werror)
target_link_libraries(video2md_tests PRIVATE video2md_core GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(video2md_tests)
