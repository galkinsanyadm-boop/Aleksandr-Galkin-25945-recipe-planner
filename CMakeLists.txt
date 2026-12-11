cmake_minimum_required(VERSION 3.24)
project(recipe_planner LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(MSVC)
    add_compile_options(/utf-8)
endif()

find_package(Qt6 REQUIRED COMPONENTS Widgets Sql)
include(CTest)
option(ENABLE_COVERAGE "Collect Clang coverage data" OFF)

add_library(recipe_data STATIC src/model.cpp src/storage.cpp)
target_include_directories(recipe_data PUBLIC src)
target_link_libraries(recipe_data PUBLIC Qt6::Sql)

add_library(recipe_window STATIC src/main_window.cpp)
target_link_libraries(recipe_window PUBLIC recipe_data Qt6::Widgets)

add_executable(recipe_planner WIN32 MACOSX_BUNDLE src/main.cpp)
target_link_libraries(recipe_planner PRIVATE recipe_window)
set_target_properties(recipe_planner PROPERTIES MACOSX_BUNDLE_BUNDLE_NAME "Recipe Planner")

if(BUILD_TESTING)
    find_package(Qt6 REQUIRED COMPONENTS Test)
    find_package(GTest CONFIG QUIET)
    if(NOT GTest_FOUND)
        include(FetchContent)
        FetchContent_Declare(googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.zip
            DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
        set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(recipe_tests tests/main.cpp tests/model_test.cpp
        tests/storage_test.cpp tests/window_test.cpp)
    target_link_libraries(recipe_tests PRIVATE recipe_window GTest::gtest Qt6::Test)
    include(GoogleTest)
    gtest_discover_tests(recipe_tests DISCOVERY_MODE PRE_TEST)

    add_test(NAME AppStarts COMMAND recipe_planner --check-startup "${CMAKE_CURRENT_BINARY_DIR}/startup-test")
    add_test(NAME AppRejectsInvalidDataDirectory
        COMMAND recipe_planner --check-startup "${CMAKE_CURRENT_SOURCE_DIR}/CMakeLists.txt")
    add_test(NAME AppRejectsEmptyDataDirectory COMMAND recipe_planner --check-startup=)
    set_tests_properties(AppStarts AppRejectsInvalidDataDirectory AppRejectsEmptyDataDirectory PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 10)
    set_tests_properties(AppRejectsInvalidDataDirectory AppRejectsEmptyDataDirectory PROPERTIES WILL_FAIL TRUE)
endif()

if(ENABLE_COVERAGE)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "ENABLE_COVERAGE requires a Clang compiler")
    endif()
    foreach(target recipe_data recipe_window recipe_planner recipe_tests)
        if(TARGET ${target})
            target_compile_options(${target} PRIVATE -fprofile-instr-generate -fcoverage-mapping)
            target_link_options(${target} PRIVATE -fprofile-instr-generate)
        endif()
    endforeach()
endif()
