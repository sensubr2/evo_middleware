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

   set(This Evo_MH_NOTIFICATION_SERVICES_Test)
   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CPOSITON_MAKE_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/engine/)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)

   set(EMPTY_HEADERS_DIRS
        ${BASEDIR}/MH_NOTIFICATION_SERVICES/)


   set(EMPTY_HEADERS
        ${BASEDIR}/MH_NOTIFICATION_SERVICES/xapp_helper.h
        ${BASEDIR}/MH_NOTIFICATION_SERVICES/ip_xmpp_adpt.h
        ${BASEDIR}/MH_NOTIFICATION_SERVICES/sysinit_api.h)

   file(MAKE_DIRECTORY ${EMPTY_HEADERS_DIRS})

   file(GLOB_RECURSE EMPTY_HEADERS_AVAILABLE "${BASEDIR}/*")

   if (EMPTY_HEADERS_AVAILABLE)
       message("Skip already generated headers to avoid rebuild")
       list(REMOVE_ITEM EMPTY_HEADERS ${EMPTY_HEADERS_AVAILABLE})
   endif ()

   if (EMPTY_HEADERS)
       file(TOUCH ${EMPTY_HEADERS})
   endif ()


   if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET})
      message(FATAL_ERROR "${EMPTY_HEADERS_INC_OFFSET} do not exist")
   else()
   if (EMPTY_HEADERS)
       file(TOUCH ${EMPTY_HEADERS})
   endif ()
   endif()

#Added below based on defines used for Astro IVP projects
   add_definitions(
    -DFEATURE_EPGE_NVRAM_TLV_FORMAT
    -DEPGE_NVRAM_UPDATE_VERSION=1
    -DFEATURE_PRE_INTEGRATED_OTT_APPS
    -DFEATURE_WIFI_CLIENT_SUPPORT
    -DFEATURE_AUTO_STANDBY
    -DFEATURE_INFINITE_UX_SUPPORT
    -DALIGN_WITH_OVP
    -DENABLE_SAFEC_LIB_SUPPORT
    -DFEATURE_DCSS_REPROGRAMMING
    -DFEATURE_REF_API_SUPPORT
    -DFEATURE_CMAF_2_0
    -DENABLED_WATER_MARKING_SUPPORT
    -DFEATURE_BMAIL
    -DENABLE_LP64_SUPPORT
    -DFEATURE_PLUGGABLE_DEVICE
    -DFEATURE_IP_SUPPORT
    -DFEATURE_HDSUPPORT
    -DFEATURE_XTV_TWO_STEP_INIT
    -DFEATURE_OPEN_APP_SUPPORT
    -DFEATURE_NETWORK_SCAN
    -DFEATURE_WIFI_USB_CLIENT_SUPPORT)

   include_directories(
        ${EMPTY_HEADERS_INC_OFFSET}/projects/
        ${EMPTY_HEADERS_INC_OFFSET}/MH_NOTIFICATION_SERVICES/
        ${INC_FILE_OFFSET}//evo_middleware/system/cmcf_evolution/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/nds/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvser_inc_comp/mor/
        ${INC_FILE_OFFSET}/evo_middleware/engine/interactiveheaders/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/code/storage/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/sdbm/include/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/nds_include/mor/
        ${INC_FILE_OFFSET}/evo_middleware/engine/psclite/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/LPS/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/httpc/dep/headerfiles/cmcf_evolution/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/sqlite/3_8_11/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include/
        ${INC_FILE_OFFSET}/ciscosafec/include/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/btmanager/inc/
        ${INC_FILE_OFFSET}/evo_middleware/security/watermark/include/
        ${INC_FILE_OFFSET}/evo_middleware/network/SSM_UPNP/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/common/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/evo/server/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/core/nwm/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/evo/server/src/service_provider/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/evo/server/src/service_provider/src/ref_api/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/service_provider/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/service_provider/private/inc
        ${INC_FILE_OFFSET}/evo_middleware/network/service_provider/src/ref_api/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/service_provider/src/middleware_api/inc/
        ${INC_FILE_OFFSET}/evo_middleware/system/ipc_fw/ipcutil/inc/
        ${INC_FILE_OFFSET}/evo_middleware/system/ipc_fw/ipc/inc/
        ${INC_FILE_OFFSET}/evo_middleware/system/Processes/config/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/NS/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/NSClient/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/RNC/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/RNC/src/xcl/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/RNC/src/common/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/RNC/src/server/evo/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/RNC/src/server/evo/payload/
        ${MOCK_FILE_OFFSET}/MH_NOTIFICATION_SERVICES/RNC/src/server/evo/
        ${MOCK_FILE_OFFSET}/ciscosafec/
        ${MOCK_FILE_OFFSET})

    set(TEST_FILES
        RNC/src/server/evo/appengtmsTest.cpp
        NSClient/src/clienteventlistnerTest.cpp)

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/MH_NOTIFICATION_SERVICES/RNC/src/server/evo/appeng_tms.c
        ${SRC_FILE_OFFSET}/MH_NOTIFICATION_SERVICES/NSClient/src/clienteventlistener.c)

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/MH_NOTIFICATION_SERVICES/RNC/src/server/evo/appeng_tms.cpp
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



