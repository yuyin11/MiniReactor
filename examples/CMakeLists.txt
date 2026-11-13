
add_executable(test_timer test_timer.cpp)
target_link_libraries(test_timer PRIVATE reactor_net)
add_executable(echo_server echo_server.cpp)
target_link_libraries(echo_server PRIVATE reactor_net)
