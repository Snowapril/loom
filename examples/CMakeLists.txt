add_executable(loom_example_minimal minimal/main.cpp)
target_link_libraries(loom_example_minimal PRIVATE loom::loom)
loom_set_warnings(loom_example_minimal)
