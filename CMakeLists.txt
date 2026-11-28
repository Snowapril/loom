cmake_minimum_required(VERSION 3.21)

project(loom
    VERSION 0.1.0
    DESCRIPTION "Graphics-API-agnostic render graph"
    LANGUAGES CXX)

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")

option(LOOM_BUILD_TESTS    "Build loom unit tests"         ${PROJECT_IS_TOP_LEVEL})
option(LOOM_BUILD_DOCS     "Build API docs with Doxygen"   OFF)
option(LOOM_WARNINGS_AS_ERRORS "Treat warnings as errors"  OFF)
option(LOOM_INSTALL        "Generate install/export rules" ${PROJECT_IS_TOP_LEVEL})

include(GNUInstallDirs)
include(LoomWarnings)
include(LoomTooling)

# ---- Core library (zero third-party dependencies) ---------------------------
# Header-only until the first implementation file lands in src/.
add_library(loom INTERFACE)
add_library(loom::loom ALIAS loom)

target_compile_features(loom INTERFACE cxx_std_20)
target_include_directories(loom INTERFACE
    $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

# ---- Optional parts (third-party deps are fetched only here) ----------------
if(LOOM_BUILD_TESTS OR LOOM_BUILD_DOCS)
    include(CPM)
endif()

if(LOOM_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

if(LOOM_BUILD_DOCS)
    add_subdirectory(docs)
endif()

if(LOOM_INSTALL)
    include(LoomInstall)
endif()
