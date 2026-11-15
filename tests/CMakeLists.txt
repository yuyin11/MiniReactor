
find_package(Catch2 3 REQUIRED)

add_executable(test_reactor
  ${CMAKE_CURRENT_SOURCE_DIR}/test_buffer.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/test_timerqueue.cpp
  ${CMAKE_CURRENT_SOURCE_DIR}/test_tcpserver.cpp
)

target_link_libraries(test_reactor
  PRIVATE
    Catch2::Catch2WithMain
    reactor_net
)

include(Catch)

catch_discover_tests(test_reactor)
