##############################################################################
# Copyright (c) Synamedia Limited 2026
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  CMakeLists.txt
#  Description  :  Build entry point for casm L2 component tests.
#
##############################################################################
cmake_minimum_required(VERSION 3.11)

   set(This Evo_casm_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 17)
   set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_POSITION_INDEPENDENT_CODE ON)

   set(TEST_FILE_OFFSET ./)
   # SRC_FILE_OFFSET: 5 levels up to parent-of-repo, then evo_middleware/security/casm
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/security/casm)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../L2Mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)
   set(BASEDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../headers)

   # Create empty header directories/files for generated headers that are not present
   set(EMPTY_HEADERS_DIRS
        ${BASEDIR}/casm/
        ${BASEDIR}/projects/)

   set(EMPTY_HEADERS
       ${BASEDIR}/projects/memcfg_project.h
       ${BASEDIR}/projects/nvcfg_project.h
       ${BASEDIR}/projects/stubs.h
   )

   file(MAKE_DIRECTORY ${EMPTY_HEADERS_DIRS})

   if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET})
      message(FATAL_ERROR "${EMPTY_HEADERS_INC_OFFSET} do not exist")
   endif()

   # These generated project headers are expected by shared L2 mocks.
   # Touch them during configure once the shared headers tree is available.
   file(MAKE_DIRECTORY ${BASEDIR}/projects/)
   file(TOUCH ${EMPTY_HEADERS})

   include(defines.mk)

   include(include.mk)

   set(TEST_FILES
       casmTest.cpp
   )

   include(src.mk)

   set(MOCK_FILES
       # L2 testing: external dependency mocks only
       # casm source files are compiled directly (see src.mk)
       # casmCommonMock is NOT included — casm is the component under test
       ${MOCK_FILE_OFFSET}/core_4_0/core_4_0CommonMock.cpp
       ${MOCK_FILE_OFFSET}/ucos_wrap/ucos_wrapCommonMock.cpp
   )

   include(FetchContent)

   FetchContent_Declare(googletest
       URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip)

   FetchContent_MakeAvailable(googletest)

   add_executable(${This}
   ${SOURCE_FILES}
   ${MOCK_FILES}
   ${TEST_FILES})

   target_link_libraries(${This} PUBLIC
   gtest_main
   pthread
   gmock_main
   gmock
   gcov)

   enable_testing()
