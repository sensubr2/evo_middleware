cmake_minimum_required(VERSION 3.19)

project(oss-sdk)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)
list(APPEND CMAKE_MODULE_PATH "${CMAKE_SOURCE_DIR}/cmake")

include(ExternalProject)

ExternalProject_Add(
  zlib
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/third_party/zlib
  CMAKE_ARGS -DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
             -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
             -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
             -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
  INSTALL_COMMAND make -j4 install
  UPDATE_COMMAND ""
  TEST_COMMAND ""
  BUILD_COMMAND "")

set(OPENSSL_PATCH_COMMAND "")

if (${OPENSSL_VERSION} STREQUAL "1.0.2p-20220130")
  set(OPENSSL_PATCH_COMMAND patch -p1 < ${CMAKE_CURRENT_SOURCE_DIR}/patches/openssl_${OPENSSL_VERSION}/0001-version-difference-between-cmake-Configure-based-bui.patch)
endif()

ExternalProject_Add(
  openssl
  DEPENDS zlib
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/third_party/openssl_${OPENSSL_VERSION}
  GIT_REPOSITORY https://github.com/janbar/openssl-cmake.git
  GIT_TAG ${OPENSSL_VERSION}
  GIT_PROGRESS 1
  PATCH_COMMAND ${OPENSSL_PATCH_COMMAND}
  CMAKE_ARGS -DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
             -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
             -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
             -DCMAKE_FIND_ROOT_PATH=${CMAKE_FIND_ROOT_PATH}
             -DBUILD_SHARED_LIBS=ON
             -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
  INSTALL_COMMAND make -j4 install
  UPDATE_COMMAND ""
  TEST_COMMAND ""
  BUILD_COMMAND "")

ExternalProject_Add(
  curl
  DEPENDS zlib openssl
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/third_party/curl
  CMAKE_ARGS -DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
             -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
             -DCMAKE_C_COMPILER=${CMAKE_C_COMPILER}
             -DCMAKE_FIND_ROOT_PATH=${CMAKE_FIND_ROOT_PATH}
             -DBUILD_SHARED_LIBS=${BUILD_SHARED_LIBS}
             -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
             -DCMAKE_INSTALL_LIBDIR=lib
  INSTALL_COMMAND make -j4 install
  UPDATE_COMMAND ""
  TEST_COMMAND ""
  BUILD_COMMAND "")

# Avoid parallel builds for aws aws-sdk
# Aws SDK use Unity builds (amalgamated source), therefore requires RAM > 16GB for parallel builds
# On Dev / CI servers we have 8GB Max RAM
ExternalProject_Add(
  aws-sdk
  DEPENDS curl
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/third_party/aws-sdk-cpp
  GIT_SUBMODULES crt/aws-crt-cpp aws-cpp-sdk-cognito-identity aws-cpp-sdk-identity-management
  LIST_SEPARATOR "!"
  CMAKE_ARGS -DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
             -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
             -DBUILD_ONLY=cognito-identity!identity-management!sts!s3!kinesis
             -DENABLE_TESTING=OFF
             -DMINIMIZE_SIZE=ON
             -DBUILD_SHARED_LIBS=${BUILD_SHARED_LIBS}
             -DCMAKE_FIND_ROOT_PATH=${CMAKE_FIND_ROOT_PATH}
             -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
             -DENABLE_VIRTUAL_OPERATIONS=OFF
             -DCMAKE_INSTALL_LIBDIR=lib
  INSTALL_COMMAND make -j1 install
  UPDATE_COMMAND ""
  TEST_COMMAND ""
  BUILD_COMMAND "")

ExternalProject_Add(
  spdlog
  DEPENDS aws-sdk
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/third_party/spdlog
  CMAKE_ARGS -DCMAKE_INSTALL_PREFIX=${CMAKE_INSTALL_PREFIX}
             -DASIO_ENABLE_TESTS=OFF
             -DCMAKE_CXX_COMPILER=${CMAKE_CXX_COMPILER}
             -DCMAKE_FIND_ROOT_PATH=${CMAKE_FIND_ROOT_PATH}
             -DCMAKE_BUILD_TYPE=${CMAKE_BUILD_TYPE}
             -DSPDLOG_BUILD_TESTS=OFF
             -DSPDLOG_BUILD_EXAMPLE=OFF
             -DCMAKE_INSTALL_LIBDIR=lib
  INSTALL_COMMAND make -j4 install
)

ExternalProject_Add(
  asio
  DEPENDS aws-sdk
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/third_party/asio
  BUILD_IN_SOURCE YES
  CONFIGURE_COMMAND cd asio && ./autogen.sh && ./configure --prefix=${CMAKE_INSTALL_PREFIX} --without-boost
  BUILD_COMMAND cd asio && make -j4
  INSTALL_COMMAND cd asio && make install
)

# Setup boost user config so that it uses the same c++ compiler as other components:
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  set (BOOST_COMPILER_TAG "gcc")
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
  set (BOOST_COMPILER_TAG "clang")
  set(B2_OPTIONS ${B2_OPTIONS} "toolset=clang")
elseif(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
  set (BOOST_COMPILER_TAG "darwin")
  set(B2_OPTIONS ${B2_OPTIONS} "toolset=clang")
endif()


set (BOOST_PREFIX $ENV{DESTDIR}${CMAKE_INSTALL_PREFIX})
message (BOOST_PREFIX=${BOOST_PREFIX})

if (BOOST_COMPILER_TAG)
  set(BOOST_UCONFIG "${CMAKE_BINARY_DIR}/user-config.jam")
  file(WRITE "${BOOST_UCONFIG}" "using ${BOOST_COMPILER_TAG} : : \"${CMAKE_CXX_COMPILER}\" ;\n")
  set(BOOST_PATCH_COMMAND ${CMAKE_COMMAND} -E copy ${BOOST_UCONFIG} tools/build/src/user-config.jam)
endif()

# Please note BUILD_IN_SOURCE
ExternalProject_Add(
  boost
  DEPENDS asio
  SOURCE_DIR ${CMAKE_CURRENT_LIST_DIR}/third_party/boost
  BUILD_IN_SOURCE YES
  PATCH_COMMAND ${BOOST_PATCH_COMMAND}
  CONFIGURE_COMMAND ./bootstrap.sh --prefix=${BOOST_PREFIX} --without-icu --with-libraries=filesystem,serialization
  BUILD_COMMAND ./b2 install -j4  link=static cxxflags=-fPIC cflags=-fPIC ${B2_OPTIONS}
  INSTALL_COMMAND ""
  UPDATE_COMMAND ""
  TEST_COMMAND "")
