cmake_minimum_required(VERSION 3.14)
project(idro CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ── Исходники библиотеки (без main) ──────────────────────────────────────
add_library(idro_lib STATIC
    src/Config.cpp
    src/FileTape.cpp
    src/TapeSorter.cpp
)
target_include_directories(idro_lib PUBLIC include)

# ── Исполняемый файл ──────────────────────────────────────────────────────
add_executable(idro src/main.cpp)
target_link_libraries(idro PRIVATE idro_lib)

# ── Тесты ────────────────────────────────────────────────────────────────
include(FetchContent)
FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG        v1.14.0
)
# Отключаем установку gtest в систему
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
# Используем тот же CRT, что и наш проект (DLL runtime = /MD / /MDd)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

enable_testing()

add_executable(idro_tests
    tests/test_file_tape.cpp
    tests/test_sorter.cpp
)
target_link_libraries(idro_tests PRIVATE idro_lib GTest::gtest GTest::gtest_main)
target_include_directories(idro_tests PRIVATE include)

include(GoogleTest)
gtest_discover_tests(idro_tests)
