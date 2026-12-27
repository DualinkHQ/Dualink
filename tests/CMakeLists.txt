qt_add_executable(session_test test.cpp)
target_link_libraries(session_test PRIVATE dualink_session Qt6::Test)
add_test(NAME authenticated-session COMMAND session_test)
set_tests_properties(authenticated-session PROPERTIES TIMEOUT 80)
