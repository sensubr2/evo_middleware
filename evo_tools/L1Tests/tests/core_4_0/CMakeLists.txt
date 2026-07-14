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

   set(This Evo_core_4_0_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CPOSITON_MAKE_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/core/)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)
   set(EMPTY_HEADERS_INC_OFFSET ${CMAKE_CURRENT_SOURCE_DIR}/../../headers)

    set(EMPTY_HEADERS
         ${BASEDIR}/core_4_0/low_spd.h
         ${BASEDIR}/core_4_0/dfiltbuf.h
         ${BASEDIR}/core_4_0/pmt_rcpb.h)

   if(NOT EXISTS ${EMPTY_HEADERS_INC_OFFSET})
        message(FATAL_ERROR "${EMPTY_HEADERS_INC_OFFSET} does not exist")
   else()
   if (EMPTY_HEADERS)
        file(TOUCH ${EMPTY_HEADERS})
   endif ()

   endif()

    add_definitions(
        -DLINT_ERRORS_ONLY=;
        -DLINT_RESTORE=;
        -DENABLE_HDMI_CEC_SUPPORT
        -DCDI_IOCTL_DEFINITIONS=\"ioctl_magic.h\"
        -DENABLE_MQTT_CLIENT_SUPPORT
        -DFEATURE_EPGE_NVRAM_TLV_FORMAT
        -DENABLE_SAFEC_LIB_SUPPORT=1
        -DEOK=0
        -DEPGE_NVRAM_UPDATE_VERSION=1
        -DCDI=1
        -DENABLE_AUDIO_RESOURCES_RELEASE=1
        -DFEATURE_OPEN_APP_SUPPORT
        -DFEATURE_APPSTORE=1
        -DEPGE_NV_MAX_ENTRY_POINTS=16
        -DEPGE_NV_MAX_SATELLITE_NAME=16
        -DENABLE_VSK_EVENT_TO_KEY_MAP=1
        -DEITSC_FAST_LOAD=8
        -DEITSC_OPEN_FILTER_MONITORING
        -DSTORE_EITSC_ONLY_IN_CDB
        -DCDB_USED
        -DCLIENT_FP_MONITOR_NIT_LINKAGE=0xBE
        -DENABLE_LP64_SUPPORT
        -DENHANCED_DB_CRID_SEARCH
        -DSERIES_LINK
        -DBFS_SECTOR_SIZE_PARTITION_A=0
        -DCDB_ENABLE_TMPFS
        -DCDB_EXTENDED_SERVICES_SUPPORT)

   include_directories(
        ${EMPTY_HEADERS_INC_OFFSET}/projects/
        ${EMPTY_HEADERS_INC_OFFSET}/core_4_0/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/voicecontroller/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/httpc/dep/headerfiles/cmcf_evolution/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/servmon/code/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/voicecontroller/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/dvbsi/code/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/dbman/code/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/cdb/code/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/httpc/dep/headerfiles/mhcore/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/common_utils/http_client/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/httpc/dep/headerfiles/mhcore/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/system/cmcf_evolution/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtv/xtvser/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtv/include/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/ucos_wrap/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/common/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/CDI/include/
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/pccompile/includes/xtv/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/nds_include/mor/
        ${INC_FILE_OFFSET}/evo_middleware/engine/psclite/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/include/
        ${INC_FILE_OFFSET}/evo_middleware/network/mhc_http_wrapper/inc/
        ${INC_FILE_OFFSET}/common_utils/http_client/include/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/core/nwm/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/core/proxy/src/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/core/proxy/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/evo/utils/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/RNC/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MH_NOTIFICATION_SERVICES/mqtt/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/nds/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MHC_ACM/appstore/include/
        ${INC_FILE_OFFSET}/ciscosafec/include/
        ${MOCK_FILE_OFFSET}/core_4_0/servmon/
        ${MOCK_FILE_OFFSET}/core_4_0/mw_cfg/
        ${MOCK_FILE_OFFSET}/core_4_0/cdb/
        ${MOCK_FILE_OFFSET}/core_4_0/voicecontroller/
        ${MOCK_FILE_OFFSET}/core_4_0/dvbsi/
        ${MOCK_FILE_OFFSET}/core_4_0/dbman/
        ${MOCK_FILE_OFFSET}/ciscosafec/
        ${MOCK_FILE_OFFSET})

    set(TEST_FILES
        servmon/compctrlTest.cpp
        voicecontroller/vc_vskTest.cpp
        servmon/apisvmTest.cpp
        mw_cfg/client_cfgTest.cpp
        cdb/progGridCommonTest.cpp
        cdb/progGridTest.cpp
        dvbsi/eitsc_nqTest.cpp
        dbman/eitsc_tbTest.cpp)

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/core_4_0/servmon/code/compctrl.c
        ${SRC_FILE_OFFSET}/core_4_0/voicecontroller/code/vc_vsk.c
        ${SRC_FILE_OFFSET}/core_4_0/servmon/code/apisvm.c
        ${SRC_FILE_OFFSET}/core_4_0/mw_cfg/code/client_cfg.c
        ${SRC_FILE_OFFSET}/core_4_0/cdb/code/proggrid_common.c
        ${SRC_FILE_OFFSET}/core_4_0/cdb/code/proggrid.c
        ${SRC_FILE_OFFSET}/core_4_0/dvbsi/code/eitsc_nq.c
        ${SRC_FILE_OFFSET}/core_4_0/dbman/code/eitsc_tb.c)

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/core_4_0/servmon/compctrl.cpp
        ${MOCK_FILE_OFFSET}/core_4_0/voicecontroller/vc_vsk.cpp
        ${MOCK_FILE_OFFSET}/core_4_0/servmon/apisvm.cpp
        ${MOCK_FILE_OFFSET}/core_4_0/mw_cfg/client_cfg.cpp
        ${MOCK_FILE_OFFSET}/core_4_0/cdb/progGridMock.cpp
        ${MOCK_FILE_OFFSET}/core_4_0/dvbsi/eitsc_nq.cpp
        ${MOCK_FILE_OFFSET}/core_4_0/dbman/eitsc_tb.cpp
        ${MOCK_FILE_OFFSET}/ciscosafec/ciscosafecMock.cpp)

    include(FetchContent)

    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip)

    FetchContent_MakeAvailable(googletest)

    add_executable(${This}
        ${TEST_FILES}
        ${MOCK_FILES}
        ${SOURCE_FILES})

    target_link_libraries(${This} PUBLIC
        gtest_main
        pthread
        gmock_main
        gmock)

enable_testing()

