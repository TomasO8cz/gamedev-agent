cmake_minimum_required(VERSION 3.16)
project(BlackFrequencyLogicTests CXX)

# Compiles the engine-independent rules in Source/BlackFrequency/Public/Logic without Unreal.
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(BFLogicTests LogicTests.cpp RadioInventoryTests.cpp)
target_include_directories(BFLogicTests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../Source/BlackFrequency/Public)

if(MSVC)
  target_compile_options(BFLogicTests PRIVATE /W4 /WX)
else()
  target_compile_options(BFLogicTests PRIVATE -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Werror)
endif()

enable_testing()
add_test(NAME BFLogicTests COMMAND BFLogicTests)
