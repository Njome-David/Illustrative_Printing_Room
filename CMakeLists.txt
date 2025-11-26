cmake_minimum_required(VERSION 3.10)
project(PrinterComposite)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Find threads
find_package(Threads REQUIRED)

# Include directories
include_directories(include)

# Executable principal
add_executable(printer_system src/main.cpp)
target_compile_options(printer_system PRIVATE -Wall -Wextra -O2)
target_compile_definitions(printer_system PRIVATE _GLIBCXX_USE_NANOSLEEP)
target_link_libraries(printer_system Threads::Threads)

# Tests
add_executable(test_system tests/test_system.cpp)
target_compile_options(test_system PRIVATE -Wall -Wextra)
target_compile_definitions(test_system PRIVATE _GLIBCXX_USE_NANOSLEEP)
target_link_libraries(test_system Threads::Threads)

# Enable testing
enable_testing()
add_test(NAME PrinterSystemTest COMMAND test_system)