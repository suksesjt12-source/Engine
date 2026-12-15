cmake_minimum_required(VERSION 3.20)
project(engine_runtime VERSION 0.3.0 LANGUAGES C CXX)

option(ENGINE_BUILD_TESTS "Build runtime-core tests" ON)
option(ENGINE_BUILD_CLI "Build the diagnostic CLI" ON)
set(ENGINE_SODIUM_ROOT "" CACHE PATH "Prefix containing the pinned libsodium headers and static library")

find_path(ENGINE_SODIUM_INCLUDE_DIR sodium.h
    HINTS "${ENGINE_SODIUM_ROOT}/include")
find_library(ENGINE_SODIUM_LIBRARY NAMES sodium
    HINTS "${ENGINE_SODIUM_ROOT}/lib")
if(NOT ENGINE_SODIUM_INCLUDE_DIR OR NOT ENGINE_SODIUM_LIBRARY)
    message(FATAL_ERROR
        "libsodium is required. Build the pinned libsodium release and set ENGINE_SODIUM_ROOT, "
        "or provide ENGINE_SODIUM_INCLUDE_DIR and ENGINE_SODIUM_LIBRARY.")
endif()

add_library(engine_core
    src/runtime_engine.cpp
    src/execution_pipeline.cpp
    src/execution_environment.cpp
    src/wine_fex_package.cpp
    src/runtime_package_manifest.cpp
    src/runtime_package_signature.cpp
    src/runtime_package_session.cpp
    src/windows_game_runner.cpp
)
if(UNIX OR ANDROID)
    target_sources(engine_core PRIVATE src/process_adapter.cpp)
endif()
target_include_directories(engine_core PUBLIC include PRIVATE "${ENGINE_SODIUM_INCLUDE_DIR}")
target_link_libraries(engine_core PRIVATE "${ENGINE_SODIUM_LIBRARY}")
target_compile_features(engine_core PUBLIC cxx_std_20)
set_target_properties(engine_core PROPERTIES POSITION_INDEPENDENT_CODE ON)

if(ANDROID)
    target_compile_definitions(engine_core PUBLIC ENGINE_PLATFORM_ANDROID=1)
else()
    target_compile_definitions(engine_core PUBLIC ENGINE_PLATFORM_HOST=1)
endif()

if(ENGINE_BUILD_CLI AND NOT ANDROID)
    add_executable(engine-runtime src/main.cpp)
    target_link_libraries(engine-runtime PRIVATE engine_core)
    target_compile_definitions(engine-runtime PRIVATE ENGINE_RUNTIME_VERSION="${PROJECT_VERSION}")
endif()

if(ENGINE_BUILD_TESTS)
    enable_testing()
    add_executable(engine_core_tests tests/runtime_engine_tests.cpp)
    target_link_libraries(engine_core_tests PRIVATE engine_core)
    add_test(NAME engine_core_tests COMMAND engine_core_tests)

    add_executable(execution_pipeline_tests tests/execution_pipeline_tests.cpp)
    target_link_libraries(execution_pipeline_tests PRIVATE engine_core)
    add_test(NAME execution_pipeline_tests COMMAND execution_pipeline_tests)

    add_executable(execution_environment_tests tests/execution_environment_tests.cpp)
    target_link_libraries(execution_environment_tests PRIVATE engine_core)
    add_test(NAME execution_environment_tests COMMAND execution_environment_tests)

    add_executable(wine_fex_package_tests tests/wine_fex_package_tests.cpp)
    target_link_libraries(wine_fex_package_tests PRIVATE engine_core)
    add_test(NAME wine_fex_package_tests COMMAND wine_fex_package_tests)

    add_executable(runtime_package_manifest_tests tests/runtime_package_manifest_tests.cpp)
    target_link_libraries(runtime_package_manifest_tests PRIVATE engine_core)
    add_test(NAME runtime_package_manifest_tests COMMAND runtime_package_manifest_tests)

    # Use libsodium itself to generate the deterministic Ed25519 test fixture.
    add_executable(runtime_package_signature_tests tests/runtime_package_signature_tests.cpp)
    target_include_directories(runtime_package_signature_tests PRIVATE "${ENGINE_SODIUM_INCLUDE_DIR}")
    target_link_libraries(runtime_package_signature_tests PRIVATE engine_core)
    add_test(NAME runtime_package_signature_tests COMMAND runtime_package_signature_tests)

    add_executable(runtime_package_abi_tests tests/runtime_package_abi_tests.cpp)
    target_link_libraries(runtime_package_abi_tests PRIVATE engine_core)
    add_test(NAME runtime_package_abi_tests COMMAND runtime_package_abi_tests)

    if(UNIX OR ANDROID)
        add_executable(process_adapter_tests tests/process_adapter_tests.cpp)
        target_link_libraries(process_adapter_tests PRIVATE engine_core)
        add_test(NAME process_adapter_tests COMMAND process_adapter_tests)

        add_executable(windows_game_runner_tests tests/windows_game_runner_tests.cpp)
        target_link_libraries(windows_game_runner_tests PRIVATE engine_core)
        add_test(NAME windows_game_runner_tests COMMAND windows_game_runner_tests)
    endif()

    # The tests use assert() as their lightweight assertion mechanism. Release
    # builds define NDEBUG by default, so explicitly keep assertions enabled.
    set(engine_test_targets
        engine_core_tests
        execution_pipeline_tests
        execution_environment_tests
        wine_fex_package_tests
        runtime_package_manifest_tests
        runtime_package_signature_tests
        runtime_package_abi_tests
    )
    if(UNIX OR ANDROID)
        list(APPEND engine_test_targets process_adapter_tests windows_game_runner_tests)
    endif()
    foreach(test_target IN LISTS engine_test_targets)
        target_compile_options(${test_target} PRIVATE
            $<$<CXX_COMPILER_ID:GNU,Clang>:-UNDEBUG>
            $<$<CXX_COMPILER_ID:MSVC>:/UNDEBUG>
        )
    endforeach()
endif()
