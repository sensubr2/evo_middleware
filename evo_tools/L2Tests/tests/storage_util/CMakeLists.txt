#############################################################################
#Copyright (c) Synamedia Limited 2025
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
##############################################################################
#
#  File Name    :  CMakeList.txt
#  Version      :
#  Type of file :  CMakefile
#  Description  :  Script to compile L2Test component CPP sources
#                  and libraries into an executable.
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version.
#
##############################################################################
cmake_minimum_required(VERSION 3.8)

   set(This Evo_storage_util_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CPOSITON_MAKE_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../../evo_middleware/engine)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)
   set(BASEDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../headers)

    set(EMPTY_HEADERS_DIRS
         ${BASEDIR}/storage_util/)

   set(EMPTY_HEADERS
      ${BASEDIR}/storage_util/client.h
   )

   file(MAKE_DIRECTORY ${EMPTY_HEADERS_DIRS})

   if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET})
      message(FATAL_ERROR "${EMPTY_HEADERS_INC_OFFSET} do not exist")
   else()
   if (EMPTY_HEADERS)
       file(TOUCH ${EMPTY_HEADERS})
   endif()
   endif()

    include(defines.mk)

    include(include.mk)

    set(TEST_FILES
	    storage_utilTest.cpp
       )

    include(src.mk)
	
    set(MOCK_FILES
	    ${MOCK_FILE_OFFSET}/core_4_0/core_4_0CommonMock.cpp
		${MOCK_FILE_OFFSET}/core_4_0/Client_CfgCommonMock.cpp
		${MOCK_FILE_OFFSET}/AppEngine/AppEngineClientdefMock.cpp
		#${MOCK_FILE_OFFSET}/casm/casmCommonMock.cpp
       )

    include(FetchContent)

    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip)

    FetchContent_MakeAvailable(googletest)

    add_executable(${This}
    ${SOURCE_FILES}
    ${TEST_FILES}
    ${MOCK_FILES})

    target_link_libraries(${This} PUBLIC
    gtest_main
    pthread
    gmock_main
    gmock)

    enable_testing()
