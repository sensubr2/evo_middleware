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

   set(This Evo_AppEngine_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CPOSITON_MAKE_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/engine)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../L2Mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)
   set(BASEDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../headers)

    set(EMPTY_HEADERS_DIRS
         ${BASEDIR}/projects/)

   set(EMPTY_HEADERS
       ${BASEDIR}/projects/memcfg_project.h
       ${BASEDIR}/projects/nvcfg_project.h
       ${BASEDIR}/projects/stubs.h
       ${BASEDIR}/mspif.h
       ${BASEDIR}/msptypes.h
       ${BASEDIR}/ABR.h
       ${BASEDIR}/safe_types.h
       ${BASEDIR}/safe_lib_errno.h
       ${BASEDIR}/safec_mem_lib.h
       ${BASEDIR}/safec_str_lib.h
       ${BASEDIR}/vgc_dsam.h
       ${BASEDIR}/vgc_drm.h
   )

   file(MAKE_DIRECTORY ${EMPTY_HEADERS_DIRS})

   if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET})
      message(FATAL_ERROR "${EMPTY_HEADERS_INC_OFFSET} do not exist")
   else()
   if (EMPTY_HEADERS)
       file(TOUCH ${EMPTY_HEADERS})
   endif ()

   # Generate dai-sdk-api.h with type definitions for L2 testing
   # Used by uplayerCommonMock.h (mock methods) and adssubst.c (runtime code)
   file(WRITE ${BASEDIR}/dai-sdk-api.h "/*
 * Stub dai-sdk-api.h for L2 test builds
 * Provides minimal DAI SDK type definitions and function declarations
 * Used to satisfy dependencies in uplayerCommonMock.cpp and adssubst.c
 */

#ifndef DAI_SDK_API_H
#define DAI_SDK_API_H

#include \"type.h\"

#ifdef __cplusplus
extern \"C\" {
#endif

/* DAI SDK Status Type */
typedef USHORT DAI_SDK_STATUS;

/* DAI SDK Status Constants */
#define DAI_SDK_STATUS_OK          (0)
#define DAI_SDK_STATUS_ERROR       (1)

/* DAI SDK Diagnostics Type Enum - used in adssubst.c and mocks */
typedef enum
{
    E_DAI_SDK_API_DIAGNOSTICS_TYPE_ATTRIBUTE = 0,
    E_DAI_SDK_API_DIAGNOSTICS_TYPE_LAST = 1,
    E_DAI_SDK_DIAGNOSTICS_TYPE_ATTRIBUTE = 0,
    E_DAI_SDK_DIAGNOSTICS_TYPE_LAST = 1
} E_DAI_SDK_API_DIAGNOSTICS_TYPE;

/* DAI SDK Run Level Type - alias for consistency */
typedef enum
{
    DAI_SDK_RUN_LEVEL_INACTIVE = 0,
    DAI_SDK_RUN_LEVEL_ACTIVE = 1
} DAI_SDK_RUN_LEVEL;

/* DAI SDK Run Level Request State Enum - used by appinit.c */
typedef enum
{
    E_DAI_SDK_RUN_LEVEL_REQUEST_STATE_INACTIVE = 0,
    E_DAI_SDK_RUN_LEVEL_REQUEST_STATE_ACTIVE = 1
} E_DAI_SDK_RUN_LEVEL_REQUEST_STATE;

/* DAI SDK API Function Declarations - Stub implementations for L2 Testing */
DAI_SDK_STATUS DAI_SDK_API_GetDiagnosticsInfo(E_DAI_SDK_API_DIAGNOSTICS_TYPE diag_info_type, uint32_t diag_buffer_len, uint8_t *diag_buffer);
DAI_SDK_STATUS DAI_SDK_API_RunLevelRequest(DAI_SDK_RUN_LEVEL dai_run_level_state);

#ifdef __cplusplus
}
#endif

#endif /* DAI_SDK_API_H */
")
   endif()

    include(defines.mk)

    include(include.mk)

    set(TEST_FILES
        global_vars.cpp
        AppEngineTest.cpp
        videoguardTest.cpp
        fpmonitorTest.cpp
        pmmTest.cpp
        autostandbyTest.cpp
        diagnosticsTest.cpp
        systemTest.cpp
        mhcclientTest.cpp
        channelsegmentationTest.cpp
        csprofileTest.cpp
        stateengineinitTest.cpp
        subscribermanagementTest.cpp)

    include(src.mk)
	
    set(MOCK_FILES
        # L2 testing: Include only external dependency mocks
        # AppEngine source files are compiled directly (see src.mk)
        ${MOCK_FILE_OFFSET}/ipc_fw/ipc_fwCommonMock.cpp
        ${MOCK_FILE_OFFSET}/core_4_0/core_4_0CommonMock.cpp
        ${MOCK_FILE_OFFSET}/core_4_0/Client_CfgCommonMock.cpp
        ${MOCK_FILE_OFFSET}/storage_util/storage_utilCommonMock.cpp
        ${MOCK_FILE_OFFSET}/cmcf_evolution/cmcf_evolutionCommonMock.cpp
        ${MOCK_FILE_OFFSET}/urcm/urcmCommonMock.cpp
        ${MOCK_FILE_OFFSET}/casm/casmCommonMock.cpp
        ${MOCK_FILE_OFFSET}/LPS/lpsapi_CommonMock.cpp
        ${MOCK_FILE_OFFSET}/xpvr/xpvrCommonMock.cpp
        ${MOCK_FILE_OFFSET}/ucos_wrap/ucos_wrapCommonMock.cpp
        ${MOCK_FILE_OFFSET}/HDI_CDI_SHIM_2_0/HDI_CDI_SHIM_2_0CommonMock.cpp
        ${MOCK_FILE_OFFSET}/MH_VWS/mh_vwsCommonMock.cpp
        ${MOCK_FILE_OFFSET}/msp/mspCommonMock.cpp
        ${MOCK_FILE_OFFSET}/deviceman/devicemanCommonMock.cpp
        ${MOCK_FILE_OFFSET}/data_provider/data_providerCommonMock.cpp
        ${MOCK_FILE_OFFSET}/mhc_http_wrapper/mhc_http_wrapperCommonMock.cpp
        ${MOCK_FILE_OFFSET}/httpserver/httpserverCommonMock.cpp
        ${MOCK_FILE_OFFSET}/xsetup/xsetupCommonMock.cpp
        ${MOCK_FILE_OFFSET}/mhc/mhcApiCommonMock.cpp
        ${MOCK_FILE_OFFSET}/xpsched/xpschedCommonMock.cpp
        ${MOCK_FILE_OFFSET}/evo_mdm/evo_mdmCommonMock.cpp
        ${MOCK_FILE_OFFSET}/Graphics/GraphicsCommonMock.cpp
        ${MOCK_FILE_OFFSET}/AppManager/AppManagerCommonMock.cpp
        ${MOCK_FILE_OFFSET}/player/uplayerCommonMock.cpp
        ${MOCK_FILE_OFFSET}/logging_client/logging_clientCommonMock.cpp
        ${MOCK_FILE_OFFSET}/MH_NOTIFICATION_SERVICES/MH_NOTIFICATION_SERVICESCommonMock.cpp
        ${MOCK_FILE_OFFSET}/mhsi/mhsiCommonMock.cpp
        ${MOCK_FILE_OFFSET}/MHC_ACM/MHC_ACMCommonMock.cpp
        ${MOCK_FILE_OFFSET}/common_utils/common_utilsCommonMock.cpp
        ${MOCK_FILE_OFFSET}/epgengine/epgengineCommonMock.cpp
        ${MOCK_FILE_OFFSET}/browser/browserCommonMock.cpp
        ${MOCK_FILE_OFFSET}/ppm/ppmCommonMock.cpp
        ${MOCK_FILE_OFFSET}/GIRGIT_MANAGER/GIRGIT_MANAGERCommonMock.cpp
        ${MOCK_FILE_OFFSET}/GIRGIT_RP/GIRGIT_RPCommonMock.cpp
        ${MOCK_FILE_OFFSET}/iEngine/iEngineCommonMock.cpp
        ${MOCK_FILE_OFFSET}/StatEngine/StatEngineCommonMock.cpp
        ${MOCK_FILE_OFFSET}/mhc_sdlm_client/mhc_sdlm_clientCommonMock.cpp
        ${MOCK_FILE_OFFSET}/AVCU/AVCUCommonMock.cpp
        ${MOCK_FILE_OFFSET}/watermark/watermarkCommonMock.cpp
        ${MOCK_FILE_OFFSET}/xclient/xclientCommonMock.cpp
        ${MOCK_FILE_OFFSET}/cloudlogger/cloudloggerCommontMock.cpp
        ${MOCK_FILE_OFFSET}/cloud_sync/cloud_syncCommonMock.cpp
        ${MOCK_FILE_OFFSET}/sdbm/sdbmCommonMock.cpp
        ${MOCK_FILE_OFFSET}/DynamicLite/DynamicLiteCommonMock.cpp
        ${MOCK_FILE_OFFSET}/MHC_STATISTICS_ENGINE/MHC_STATISTICS_ENGINECommonMock.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../../../mocks/AppEngine/statengineinit_stubs.c
        ${MOCK_FILE_OFFSET}/ciscosafec/ciscosafecCommonMock.cpp
       )

    include(FetchContent)

    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip)

    FetchContent_MakeAvailable(googletest)

    add_executable(${This}
    ${SOURCE_FILES}
    ${MOCK_FILES}
    ${TEST_FILES})
    
    set_source_files_properties(
        ${CMAKE_CURRENT_SOURCE_DIR}/../../../mocks/AppEngine/statengineinit_stubs.c
        PROPERTIES COMPILE_DEFINITIONS APPENGINE_STATENGINEINIT_USE_L2_MOCKS)

    # Scoped quotes select real VGC headers instead of generated stubs.
    # Use distinct roots: angle includes fall back after system headers,
    # keeping the VGC directory's legacy stdint.h out of system lookup.
    set_source_files_properties(subscribermanagementTest.cpp PROPERTIES
        COMPILE_FLAGS
        "-iquote ${CMAKE_CURRENT_SOURCE_DIR}/../../../../xtv -idirafter ${CMAKE_CURRENT_SOURCE_DIR}/../../../../xtv/xtvharm_g4/target/inc")

    target_link_libraries(${This} PUBLIC
    gtest_main
    pthread
    gmock_main
    gmock
    rt
    ssl
    crypto)

    enable_testing()
