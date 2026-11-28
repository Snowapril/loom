# clang-format / clang-tidy integration. Versions are pinned in tools/requirements-lint.txt.

option(LOOM_ENABLE_CLANG_TIDY "Run clang-tidy on loom targets while compiling" OFF)

if(LOOM_ENABLE_CLANG_TIDY)
    find_program(LOOM_CLANG_TIDY_EXE NAMES clang-tidy REQUIRED)
endif()

# Runs clang-tidy (config: .clang-tidy) on <target>'s sources when LOOM_ENABLE_CLANG_TIDY is ON.
function(loom_enable_clang_tidy target)
    if(LOOM_ENABLE_CLANG_TIDY)
        set_target_properties(${target} PROPERTIES CXX_CLANG_TIDY "${LOOM_CLANG_TIDY_EXE}")
    endif()
endfunction()

find_program(LOOM_CLANG_FORMAT_EXE NAMES clang-format)
if(LOOM_CLANG_FORMAT_EXE AND PROJECT_IS_TOP_LEVEL)
    file(GLOB_RECURSE LOOM_FORMAT_SOURCES CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/include/*.hpp"
        "${PROJECT_SOURCE_DIR}/src/*.cpp"
        "${PROJECT_SOURCE_DIR}/src/*.hpp"
        "${PROJECT_SOURCE_DIR}/tests/*.cpp"
        "${PROJECT_SOURCE_DIR}/tests/*.hpp"
        "${PROJECT_SOURCE_DIR}/examples/*.cpp"
        "${PROJECT_SOURCE_DIR}/examples/*.hpp")

    add_custom_target(loom_format
        COMMAND "${LOOM_CLANG_FORMAT_EXE}" -i ${LOOM_FORMAT_SOURCES}
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        COMMENT "clang-format: rewriting sources"
        VERBATIM)
    add_custom_target(loom_format_check
        COMMAND "${LOOM_CLANG_FORMAT_EXE}" --dry-run --Werror ${LOOM_FORMAT_SOURCES}
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        COMMENT "clang-format: checking sources"
        VERBATIM)
endif()
