#############################################################################
#Copyright (c) Synamedia Limited 2026
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  CMakeLists.txt
#  Version      :
#  Type of file :  CMakefile
#  Description  :  Script to compile L2Test component CPP sources
#                  and libraries into an executable.
#
##############################################################################
cmake_minimum_required(VERSION 3.8)

   set(This Evo_MHC_ACM_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 17)
   set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_POSITON_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../../evo_middleware/engine)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../L2Mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)
   set(BASEDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../headers)

   set(EMPTY_HEADERS_DIRS
        ${BASEDIR}/projects/
        ${BASEDIR}/storage_util/)

   set(EMPTY_HEADERS
       ${BASEDIR}/projects/memcfg_project.h
       ${BASEDIR}/projects/nvcfg_project.h
       ${BASEDIR}/projects/stubs.h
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
        MHC_ACMTest.cpp
        downloadmanagerTest.cpp
        appcatalogTest.cpp
        parsepaitTest.cpp
        acmpaitdataTest.cpp
    )

    include(src.mk)

    set(MOCK_FILES
        # L2 testing: external dependency mocks only
        # MHC_ACM source files are compiled directly (see src.mk)
        # MHC_ACMCommonMock is NOT included — MHC_ACM is the component under test
        ${MOCK_FILE_OFFSET}/core_4_0/core_4_0CommonMock.cpp
        ${MOCK_FILE_OFFSET}/iEngine/iEngineCommonMock.cpp
        ${MOCK_FILE_OFFSET}/cmcf_evolution/cmcf_evolutionCommonMock.cpp
        ${MOCK_FILE_OFFSET}/core_4_0/Client_CfgCommonMock.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/AppEngineCommonMock.cpp
        ${MOCK_FILE_OFFSET}/AppManager/AppManagerCommonMock.cpp
        ${MOCK_FILE_OFFSET}/storage_util/storage_utilCommonMock.cpp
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
