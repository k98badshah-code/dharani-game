cmake_minimum_required(VERSION 3.16)
project(dharani_core LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(dharani_sim STATIC
    src/sim/world_sim.cpp
    src/sim/ai_commander.cpp
    src/sim/lockstep_net.cpp
    src/sim/panchayat_guild.cpp
    src/pathing/flow_field.cpp
)

target_include_directories(dharani_sim
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/src
)

if (MSVC)
    target_compile_options(dharani_sim PRIVATE /W4 /permissive-)
else()
    target_compile_options(dharani_sim PRIVATE -Wall -Wextra -Wpedantic)
endif()

option(DHARANI_BUILD_GDEXT "Build godot-cpp shared library" OFF)
if (DHARANI_BUILD_GDEXT)
    add_library(dharani_gdext SHARED
        src/register_types.cpp
        src/dharani_bridge.cpp
    )
    target_compile_definitions(dharani_gdext PRIVATE DHARANI_BUILD_GDEXT)
    target_link_libraries(dharani_gdext PRIVATE dharani_sim)
    # Link godot-cpp when provided by the caller via -DGODOT_CPP_DIR=<path>
    if (DEFINED GODOT_CPP_DIR AND EXISTS "${GODOT_CPP_DIR}/CMakeLists.txt")
        add_subdirectory("${GODOT_CPP_DIR}" "${CMAKE_BINARY_DIR}/godot-cpp" EXCLUDE_FROM_ALL)
        target_link_libraries(dharani_gdext PRIVATE godot::cpp)
    else()
        message(WARNING "DHARANI_BUILD_GDEXT=ON but GODOT_CPP_DIR is not set or missing CMakeLists.txt")
    endif()
endif()

option(DHARANI_BUILD_TESTS "Build standalone C++ simulation unit tests" ON)

if (DHARANI_BUILD_TESTS)
    enable_testing()
    add_executable(test_dharani_sim tests/test_dharani_sim.cpp)
    target_link_libraries(test_dharani_sim PRIVATE dharani_sim)
    if (MSVC)
        target_compile_options(test_dharani_sim PRIVATE /W4 /permissive-)
    else()
        target_compile_options(test_dharani_sim PRIVATE -Wall -Wextra -Wpedantic)
    endif()
    add_test(NAME dharani_sim_tests COMMAND test_dharani_sim)
endif()
