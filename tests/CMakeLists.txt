add_executable(ilbc_test ilbc_test.cpp)
target_link_libraries(ilbc_test PRIVATE codec-ilbc)
add_test(NAME ilbc_test COMMAND ilbc_test)
