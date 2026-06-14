# Unit + smoke tests (Doc 10). Enabled with -DHELIOS_BUILD_TESTS=ON.
add_executable(helios_tests
    runner.cpp
    test_math.cpp
    test_scene.cpp)

target_link_libraries(helios_tests PRIVATE helios_core)
target_include_directories(helios_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

# Lets the scene-load test find the shipped scene.json regardless of CWD.
target_compile_definitions(helios_tests PRIVATE HELIOS_SOURCE_DIR="${CMAKE_SOURCE_DIR}")

# Deterministic math/parse + GL scene-load (GL tests self-skip with no context).
add_test(NAME unit COMMAND helios_tests)

# Smoke: launch the real app hidden, render one frame against the default scene,
# exit 0 (clean GL). Runs from the binary dir so ./assets/* resolves (Doc 10 §3).
add_test(NAME smoke COMMAND helios --frames 1 --hidden)
set_tests_properties(smoke PROPERTIES WORKING_DIRECTORY $<TARGET_FILE_DIR:helios>)
