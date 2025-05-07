cmake_minimum_required(VERSION 3.19)

project(
  "cloud_logger"
  VERSION "0.1"
  LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION TRUE)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")

# enable optimizations
set(CMAKE_CXX_FLAGS_RELEASE "${CMAKE_CXX_FLAGS_RELEASE} -Wall -fdata-sections -ffunction-sections -Os -Wl,--gc-sections -Wl,--verbose")

# These are dependencies to be built saperately refer to deps/CMakeLists.txt
find_package(AWSSDK REQUIRED COMPONENTS s3 cognito-identity identity-management)
find_package(CURL REQUIRED)
find_package(spdlog REQUIRED)
find_package(Boost 1.71 REQUIRED COMPONENTS filesystem)

# Your source files for the project
set(SOURCE_FILES src/CloudLogger.cpp src/logger.cpp src/FsUtils.cpp)

# Create your executable target
add_library(cloud_logger STATIC ${SOURCE_FILES})
target_include_directories("cloud_logger" PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../Common)

target_link_libraries("cloud_logger" PRIVATE ${AWSSDK_LINK_LIBRARIES} spdlog::spdlog CURL::libcurl Boost::filesystem)

# target_link_options("cloud_logger" PRIVATE  -flto -fwhole-program)

target_include_directories("cloud_logger" PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# enable testing by default, if cross-compiling toolchain files should
# should disable it explicitly
option(ENABLE_TESTING "Enable testing" ON)

# Check if ENABLE_TESTING is enabled
if(ENABLE_TESTING)
    # Set custom compiler flag for tests
    set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -DENABLE_TESTING")
    set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DENABLE_TESTING")
    enable_testing()
endif()

if (ENABLE_TESTING)
  message("TESTING IS ENABLED")
  include(FetchContent)
  set(FETCHCONTENT_QUIET FALSE)

  FetchContent_Declare(
    googletest
    GIT_REPOSITORY https://github.com/google/googletest.git
    GIT_TAG release-1.11.0
    GIT_PROGRESS TRUE)

  if(NOT googletest_POPULATED)
    message("populating googletest")
    FetchContent_Populate(googletest)
    add_subdirectory(${googletest_SOURCE_DIR} ${googletest_BUILD_DIR})
  endif()
endif()

if(googletest_POPULATED)
  if(CMAKE_COMPILER_IS_GNUCXX)
    # TODO CodeCoverage
    # include(CodeCoverage)
    # append_coverage_compiler_flags_to_target(${PROJECT_NAME})
    # append_coverage_compiler_flags()
  endif()

  add_subdirectory(test)
endif()
