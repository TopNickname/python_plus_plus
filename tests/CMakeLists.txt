add_executable(my_tests
    test_deque.cpp
    test_stack.cpp
    test_queue.cpp
    test_vector_n.cpp
    test_translator.cpp
)

target_link_libraries(my_tests
    PRIVATE
        my_lib
        GTest::gtest_main
)

add_test(NAME my_tests COMMAND my_tests)
