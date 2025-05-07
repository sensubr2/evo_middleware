cmake_minimum_required(VERSION 3.19)

enable_testing()
include(GoogleTest)

add_executable(cloudlogger_tests
    TestCommandParser.cpp
    TestConfig.cpp
    TestS3.cpp
    TestControlConfig.cpp
    TestFs.cpp)   # add all tests before this

target_link_libraries(
  cloudlogger_tests
  gtest
  gmock
  gtest_main
  cloud_logger
  ${AWSSDK_LINK_LIBRARIES}
  spdlog::spdlog
  CURL::libcurl)

# add private headers
target_include_directories(
  cloudlogger_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../src
                            $(CMAKE_CURRENT_SOURCE_DIR)/../../Common)

gtest_discover_tests(cloudlogger_tests)


add_executable(mor_cloudlogger main.cpp)

target_link_libraries(
  mor_cloudlogger
  cloud_logger
  ${AWSSDK_LINK_LIBRARIES}
  spdlog::spdlog
  CURL::libcurl)

# enable optimizations
target_link_options(mor_cloudlogger PRIVATE -flto -fwhole-program -Wl,--gc-sections -Wl,--verbose)
