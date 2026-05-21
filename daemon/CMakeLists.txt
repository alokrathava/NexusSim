cmake_minimum_required(VERSION 3.20)
project(nexussim_daemon
  VERSION 0.1.0
  DESCRIPTION "NexusSim C++ simulation daemon"
  LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# -----------------------------------------------------------------------------
# nlohmann/json  (v3.11.3 single-header, bundled in third_party/)
#
# Try a system-installed package first (MSYS2: pacman -S
# mingw-w64-ucrt-x86_64-nlohmann-json). Fall back to the vendored
# third_party/nlohmann/json.hpp which is committed to avoid a network
# dependency at configure time.
# -----------------------------------------------------------------------------
find_package(nlohmann_json 3.11 QUIET)

if(NOT nlohmann_json_FOUND)
  message(STATUS "nlohmann/json not found via find_package — using bundled third_party/nlohmann/json.hpp")
  add_library(nlohmann_json_bundled INTERFACE)
  add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json_bundled)
  target_include_directories(nlohmann_json_bundled INTERFACE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
  )
endif()

# -----------------------------------------------------------------------------
# nexussim_engine_core
#
# Core engine library. Owns the authoritative NexusSim engines:
# project truth, hardware graph, electrical, physical, thermal, simulation,
# diagnostics, toolchain, code-to-hardware inference.
#
# All engine logic in NexusSim lives here. TypeScript packages must not
# duplicate this behavior.
# -----------------------------------------------------------------------------
add_library(nexussim_engine_core STATIC
  src/core/EngineStatus.cpp
  src/core/Diagnostic.cpp
  src/project/ProjectEngine.cpp
  src/graph/HardwareGraphEngine.cpp
  src/electrical/ElectricalPowerEngine.cpp
  src/electrical/SchematicStore.cpp
  src/electrical/ElectricalGraph.cpp
  src/electrical/ElectricalValidator.cpp
  src/electrical/ElectricalEngine.cpp
  src/power/PowerGraph.cpp
  src/power/PowerAnalyzer.cpp
  src/power/PowerValidator.cpp
  src/power/PowerEngine.cpp
  src/physical/PhysicalLayoutEngine.cpp
  src/thermal/ThermalCoolingEngine.cpp
  src/simulation/SimulationRuntime.cpp
  src/simulation/SimulationRuntimeEngine.cpp
  src/diagnostics/DiagnosticsEngine.cpp
  src/toolchain/ToolchainEngine.cpp
  src/inference/CodeHardwareInferenceEngine.cpp
  src/registry/ComponentRegistryEngine.cpp
  src/firmware/FirmwareEngine.cpp
  src/network/NetworkEngine.cpp
  src/plugin/PluginEngine.cpp
  src/mcp/McpServerEngine.cpp
  src/importexport/ImportExportEngine.cpp
)

target_include_directories(nexussim_engine_core
  PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_features(nexussim_engine_core PUBLIC cxx_std_20)

target_link_libraries(nexussim_engine_core
  PRIVATE
    nlohmann_json::nlohmann_json
)

# -----------------------------------------------------------------------------
# nexussim_daemon executable
# -----------------------------------------------------------------------------
add_executable(nexussim_daemon
  src/main.cpp
)

target_link_libraries(nexussim_daemon
  PRIVATE
    nexussim_engine_core
)

# -----------------------------------------------------------------------------
# Tests
# -----------------------------------------------------------------------------
enable_testing()

# Smoke test: existing daemon version/build sanity
add_executable(daemon_smoke_test tests/daemon_smoke_test.cpp)
target_link_libraries(daemon_smoke_test PRIVATE nexussim_engine_core)
add_test(NAME DaemonSmokeTest COMMAND daemon_smoke_test)

# Core types test: Diagnostic, EngineStatus, Result, Error
add_executable(core_types_tests tests/core_types_tests.cpp)
target_link_libraries(core_types_tests PRIVATE nexussim_engine_core)
add_test(NAME CoreTypesTests COMMAND core_types_tests)

# Engine structure test: all engine stubs construct and return valid status
add_executable(engine_structure_tests tests/engine_structure_tests.cpp)
target_link_libraries(engine_structure_tests PRIVATE nexussim_engine_core)
add_test(NAME EngineStructureTests COMMAND engine_structure_tests)

# Engine API tests: exercise the data-model and validation rule surface added
# by Diagnostics, HardwareGraph, PhysicalLayout, ElectricalPower, Project.
add_executable(engine_api_tests tests/engine_api_tests.cpp)
target_link_libraries(engine_api_tests PRIVATE nexussim_engine_core)
add_test(NAME EngineApiTests COMMAND engine_api_tests)

# ProjectEngine filesystem tests: full create/open/validate/save lifecycle
# against real temp-directory I/O.
add_executable(project_engine_fs_tests tests/project_engine_fs_tests.cpp)
target_link_libraries(project_engine_fs_tests PRIVATE nexussim_engine_core)
add_test(NAME ProjectEngineFsTests COMMAND project_engine_fs_tests)

# ComponentRegistryEngine tests: load, lookup, search, validation, diagnostics.
add_executable(component_registry_tests tests/component_registry_tests.cpp)
target_link_libraries(component_registry_tests PRIVATE nexussim_engine_core)
add_test(NAME ComponentRegistryTests COMMAND component_registry_tests)

# ElectricalEngine tests: schematic I/O, nets, validation rules, save/load.
add_executable(electrical_engine_tests tests/electrical_engine_tests.cpp)
target_link_libraries(electrical_engine_tests PRIVATE nexussim_engine_core)
add_test(NAME ElectricalEngineTests COMMAND electrical_engine_tests)

# PowerEngine tests: power graph, analysis, validation rules, CLI report.
add_executable(power_engine_tests tests/power_engine_tests.cpp)
target_link_libraries(power_engine_tests PRIVATE nexussim_engine_core)
add_test(NAME PowerEngineTests COMMAND power_engine_tests)

# DiagnosticsEngine tests: normalization, dedup, sorting, persistence, summary.
add_executable(diagnostics_engine_tests tests/diagnostics_engine_tests.cpp)
target_link_libraries(diagnostics_engine_tests PRIVATE nexussim_engine_core)
add_test(NAME DiagnosticsEngineTests COMMAND diagnostics_engine_tests)

# FirmwareEngine tests: detection, validation, build plan creation, path safety.
add_executable(firmware_engine_tests tests/firmware_engine_tests.cpp)
target_link_libraries(firmware_engine_tests PRIVATE nexussim_engine_core)
add_test(NAME FirmwareEngineTests COMMAND firmware_engine_tests)

# SimulationRuntime tests: load, state machine, clock, GPIO propagation,
# virtual component state, sensor injection, unsupported-model diagnostics.
add_executable(simulation_runtime_tests tests/simulation_runtime_tests.cpp)
target_link_libraries(simulation_runtime_tests PRIVATE nexussim_engine_core)
add_test(NAME SimulationRuntimeTests COMMAND simulation_runtime_tests)

# NetworkEngine tests: load/save, topology mutation, all validation rules,
# BFS path resolution, and invalid-JSON resilience.
add_executable(network_engine_tests tests/network_engine_tests.cpp)
target_link_libraries(network_engine_tests PRIVATE nexussim_engine_core)
add_test(NAME NetworkEngineTests COMMAND network_engine_tests)

# PluginEngine tests: load/save, discovery, manifest validation, version compat,
# path traversal blocking, contribution collection, and disabled-plugin isolation.
add_executable(plugin_engine_tests tests/plugin_engine_tests.cpp)
target_link_libraries(plugin_engine_tests PRIVATE nexussim_engine_core)
add_test(NAME PluginEngineTests COMMAND plugin_engine_tests)

# McpServerEngine tests: listTools, listResources, project metadata resource,
# component search, electrical validate, diagnostics summary, unknown tool/resource
# errors, path traversal rejection, absolute-path rejection, and invalid JSON input.
add_executable(mcp_server_engine_tests tests/mcp_server_engine_tests.cpp)
target_link_libraries(mcp_server_engine_tests PRIVATE nexussim_engine_core)
add_test(NAME McpServerEngineTests COMMAND mcp_server_engine_tests)

# ImportExportEngine tests: export valid project, import valid project, reject
# invalid project export, reject overwrite without flag, exclude cache/logs,
# reject non-archive import, preserve metadata, export diagnostics/components JSON.
add_executable(importexport_engine_tests tests/importexport_engine_tests.cpp)
target_link_libraries(importexport_engine_tests PRIVATE nexussim_engine_core)
add_test(NAME ImportExportEngineTests COMMAND importexport_engine_tests)

# validate-all aggregator tests: DiagnosticConverters per-engine toCanonical()
# conversions, severity mapping, PhysicalLayout canonical return, aggregation
# deduplication, multi-engine DiagnosticsEngine feed.
add_executable(validate_all_tests tests/validate_all_tests.cpp)
target_link_libraries(validate_all_tests PRIVATE nexussim_engine_core)
add_test(NAME ValidateAllTests COMMAND validate_all_tests)

# JSON commands tests: create-project, open-project, runtime-snapshot,
# network-topology JSON output contracts and error cases.
add_executable(json_commands_tests tests/json_commands_tests.cpp)
target_link_libraries(json_commands_tests PRIVATE nexussim_engine_core)
add_test(NAME JsonCommandsTests COMMAND json_commands_tests)

# E2E engine stack tests: full smart-robot lifecycle across all 12 engines,
# export/import round-trip, MCP bridge, invalid-project safety, and path-traversal
# security boundary checks.
add_executable(e2e_engine_stack_tests tests/e2e/e2e_engine_stack_tests.cpp)
target_link_libraries(e2e_engine_stack_tests PRIVATE nexussim_engine_core)
add_test(NAME E2E_EngineStackTests COMMAND e2e_engine_stack_tests)
set_tests_properties(E2E_EngineStackTests PROPERTIES LABELS "E2E")

# -----------------------------------------------------------------------------
# Build summary
# -----------------------------------------------------------------------------
message(STATUS "NexusSim Daemon")
message(STATUS "  Version: ${PROJECT_VERSION}")
message(STATUS "  C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "  Build type: ${CMAKE_BUILD_TYPE}")
message(STATUS "  Engine core library: nexussim_engine_core")
