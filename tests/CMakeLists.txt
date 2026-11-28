CPMAddPackage(
    NAME doctest
    GITHUB_REPOSITORY doctest/doctest
    VERSION 2.5.3
    GIT_TAG v2.5.3
    OPTIONS "DOCTEST_NO_INSTALL ON")

add_executable(loom_tests
    main.cpp
    render_graph_tests.cpp)
target_link_libraries(loom_tests PRIVATE loom::loom doctest::doctest)
loom_set_warnings(loom_tests)

add_test(NAME loom_tests COMMAND loom_tests)
