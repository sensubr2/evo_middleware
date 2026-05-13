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
#  Description  :  Script to compile L1Test component CPP sources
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

   set(This Evo_qt_glue_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CPOSITON_MAKE_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../..)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)

   add_definitions(
        -DFEATURE_EPGE_NVRAM_TLV_FORMAT
        -DEPGE_NVRAM_UPDATE_VERSION=1
        -DFEATURE_AUTO_STANDBY_REBOOT)

   include_directories(
        ${EMPTY_HEADERS_INC_OFFSET}/projects/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/interactiveheaders/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/psclite/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvser_inc_comp/mor/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/sdbm/include/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/nds_include/mor/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/inc/
        ${INC_FILE_OFFSET}/ciscosafec/include/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/urcm/export/
        ${INC_FILE_OFFSET}/qt_glue/system/include/
        ${MOCK_FILE_OFFSET}/qt_glue/system/
        ${MOCK_FILE_OFFSET}/ciscosafec/
        ${MOCK_FILE_OFFSET})

    set(TEST_FILES
        system/EvoPlatform_apiTest.cpp)

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/code/qt_glue/system/code/EvoPlatform.c)

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/qt_glue/system/EvoPlatform.cpp
        ${MOCK_FILE_OFFSET}/ciscosafec/ciscosafecMock.cpp)

    include(FetchContent)

    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip)

    FetchContent_MakeAvailable(googletest)

    add_executable(${This}
    ${TEST_FILES}
    ${SOURCE_FILES}
    ${MOCK_FILES})

    target_link_libraries(${This} PUBLIC
    gtest_main
    pthread
    gmock_main
    gmock)
