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

   set(This Evo_Processes_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CPOSITON_MAKE_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/system/)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)

   add_definitions(
        -DFEATURE_EPGE_NVRAM_TLV_FORMAT
        -DEPGE_NVRAM_UPDATE_VERSION=1
        -DBUILD_UNIT_TEST
        -DALIGN_WITH_OVP
        -DFEATURE_HMC_NWMGR_SUPPORTED
        -DFEATURE_THERMAL_SHUTDOWN
        -DFEATURE_XTV_TWO_STEP_INIT
        -DFEATURE_PLUGGABLE_DEVICE
        -DFEATURE_USB_XTVLITE
        -DFEATURE_BMAIL
        -DFEATURE_DCSS_REPROGRAMMING
        -DFEATURE_NETWORK_SCAN
        -DENABLE_GENERIC_QR_CODE_ENCODE
        -DFEATURE_CMAF_2_0
        -DENABLED_WATER_MARKING_SUPPORT
        -DCIVOL_WATER_MARKING_USED)

   include_directories(
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/nds_include/mor/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/
        ${INC_FILE_OFFSET}/evo_middleware/system/cmcf_evolution/inc/
        ${INC_FILE_OFFSET}/evo_middleware/system/ipc_fw/ipcutil/inc/
        ${INC_FILE_OFFSET}/evo_middleware/system/ipc_fw/ipc/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/ucos_wrap/inc/
        ${INC_FILE_OFFSET}/evo_middleware/system/Processes/config/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/RNC/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/NS/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/NSClient/inc/
        ${INC_FILE_OFFSET}/qt_plugins/qt_notifications/adaptor/
        ${MOCK_FILE_OFFSET}/Processes/nsclient_process/
        ${MOCK_FILE_OFFSET})

    set(TEST_FILES
        nsclient_process/mainTest.cpp)

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/Processes/nsclient_process/main.cpp)

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/Processes/nsclient_process/main.cpp)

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
