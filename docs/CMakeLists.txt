find_package(Doxygen REQUIRED OPTIONAL_COMPONENTS dot)

CPMAddPackage(
    NAME doxygen-awesome-css
    GITHUB_REPOSITORY jothepro/doxygen-awesome-css
    GIT_TAG v2.5.0
    DOWNLOAD_ONLY YES)

set(LOOM_DOCS_OUTPUT_DIR "${CMAKE_CURRENT_BINARY_DIR}")
if(TARGET Doxygen::dot)
    set(LOOM_DOXYGEN_HAVE_DOT YES)
else()
    set(LOOM_DOXYGEN_HAVE_DOT NO)
endif()
set(LOOM_DOXYGEN_AWESOME_DIR "${doxygen-awesome-css_SOURCE_DIR}")
configure_file(Doxyfile.in "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile" @ONLY)

add_custom_target(loom_docs
    COMMAND Doxygen::doxygen "${CMAKE_CURRENT_BINARY_DIR}/Doxyfile"
    WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
    COMMENT "Generating API docs -> ${CMAKE_CURRENT_BINARY_DIR}/html"
    VERBATIM)
