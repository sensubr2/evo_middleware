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

   set(This Evo_data_provider_Test)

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
        -DFEATURE_OPTIMIZED_SERVICE_LIST=1
        -DENABLE_EMD_SUPPORT=1)

   include_directories(
        ${EMPTY_HEADERS_INC_OFFSET}/projects/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/system/code
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/httpc/dep/headerfiles/cmcf_evolution/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/sqlite/3_8_11/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/db/service/src/ons/inc
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/inc
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/db/inc
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/db/service/inc/
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/packer/native/service/inc/
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/src/inc/
        ${MOCK_FILE_OFFSET}/data_provider/service/
        ${INC_FILE_OFFSET}/evo_middleware/system/ipc_fw/ipcutil/inc
        ${INC_FILE_OFFSET}/evo_middleware/system/ipc_fw/ipc/inc
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/inc
        ${INC_FILE_OFFSET}/evo_middleware/engine/StatEngine/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/engine/interactiveheaders/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/psclite/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvser_inc_comp/mor/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/include/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/nds_include/mor/
        ${MOCK_FILE_OFFSET})
    
    set(TEST_FILES
        service/service_apiTest.cpp)

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/code/evo_middleware/metadata/data_provider/db/service/src/service_api.c)

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/data_provider/service/service_api.cpp)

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
