# Module unit tests (not copied into projects). Built alone against the engine core (mealkit_core):
#   cmake -S tests -B build/tests -G Ninja -DMEALKIT_ROOT=<engine folder> -DMEALKIT_HEADLESS_ONLY=ON
#   cmake --build build/tests && build/tests/bin/achievements_tests
# Module code is included as in a project, #include "achievements/..." (forwarding headers in the build folder).
cmake_minimum_required(VERSION 3.25)
project(achievements_tests LANGUAGES CXX)
file(TO_CMAKE_PATH "${MEALKIT_ROOT}" MEALKIT_ROOT)
include(${MEALKIT_ROOT}/cmake/MealKit.cmake)

get_filename_component(module_dir "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
file(GLOB_RECURSE module_headers CONFIGURE_DEPENDS "${module_dir}/sim/*.h" "${module_dir}/view/*.h")
foreach(h IN LISTS module_headers)
    file(RELATIVE_PATH rel "${module_dir}" "${h}")
    file(CONFIGURE OUTPUT "${CMAKE_BINARY_DIR}/inc/achievements/${rel}" CONTENT "#include \"${h}\"\n" @ONLY)
endforeach()

add_executable(achievements_tests Tests.cpp "${module_dir}/sim/AchievementSystem.cpp")
target_link_libraries(achievements_tests PRIVATE mealkit_core)
target_include_directories(achievements_tests PRIVATE "${CMAKE_BINARY_DIR}/inc")
target_compile_definitions(achievements_tests PRIVATE ACHIEVEMENTS_MODULE_DIR="${module_dir}")
