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

   set(This Evo_AppEngine_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CPOSITON_MAKE_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/engine/)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)

   set(EMPTY_HEADERS
#        New dummy headers will get added here
   )

   if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET})
      message(FATAL_ERROR "${EMPTY_HEADERS_INC_OFFSET} do not exist")
   else()
   if (EMPTY_HEADERS)
       file(TOUCH ${EMPTY_HEADERS})
   endif ()
   endif()

   # Create stub SafeC headers for standalone builds where the ciscosafec
   # library is not available (e.g., single-repo CI or local developer builds).
   set(SAFEC_STUB_DIR ${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET}/ciscosafec)
   file(MAKE_DIRECTORY ${SAFEC_STUB_DIR})

   if(NOT EXISTS ${SAFEC_STUB_DIR}/safe_types.h)
       file(WRITE ${SAFEC_STUB_DIR}/safe_types.h
[=[
/* Stub safe_types.h for L1 unit test builds. */
#ifndef SAFE_TYPES_H
#define SAFE_TYPES_H
#include <stddef.h>
#include <errno.h>
typedef int    errno_t;
typedef size_t rsize_t;
#endif /* SAFE_TYPES_H */
]=])
   endif()

   if(NOT EXISTS ${SAFEC_STUB_DIR}/safe_lib_errno.h)
       file(WRITE ${SAFEC_STUB_DIR}/safe_lib_errno.h
[=[
/* Stub safe_lib_errno.h for L1 unit test builds. */
#ifndef SAFE_LIB_ERRNO_H
#define SAFE_LIB_ERRNO_H
#include "safe_types.h"
#define EOK 0
#endif /* SAFE_LIB_ERRNO_H */
]=])
   endif()

   if(NOT EXISTS ${SAFEC_STUB_DIR}/safec_mem_lib.h)
       file(WRITE ${SAFEC_STUB_DIR}/safec_mem_lib.h
[=[
/* Stub safec_mem_lib.h for L1 unit test builds. */
#ifndef SAFEC_MEM_LIB_H
#define SAFEC_MEM_LIB_H
#include "safe_types.h"
#ifdef __cplusplus
extern "C" {
#endif
errno_t memcpy_s(void *dest, rsize_t destsz, const void *src, rsize_t count);
errno_t memcmp_s(const void *dest, rsize_t destsz, const void *src, rsize_t count, int *diff);
errno_t memset_s(void *s, rsize_t smax, int c, rsize_t n);
#ifdef __cplusplus
}
#endif
#endif /* SAFEC_MEM_LIB_H */
]=])
   endif()

   if(NOT EXISTS ${SAFEC_STUB_DIR}/safec_str_lib.h)
       file(WRITE ${SAFEC_STUB_DIR}/safec_str_lib.h
[=[
/* Stub safec_str_lib.h for L1 unit test builds. */
#ifndef SAFEC_STR_LIB_H
#define SAFEC_STR_LIB_H
#include "safe_types.h"
#ifdef __cplusplus
extern "C" {
#endif
errno_t strcpy_s(char *dest, rsize_t dmax, const char *src);
errno_t strncpy_s(char *dest, rsize_t destsz, const char *src, rsize_t count);
size_t  strnlen_s(const char *str, size_t maxlen);
errno_t strstr_s(char *s1, rsize_t s1max, const char *s2, rsize_t s2max, char **substring);
#ifdef __cplusplus
}
#endif
#endif /* SAFEC_STR_LIB_H */
]=])
   endif()

   if(NOT EXISTS ${SAFEC_STUB_DIR}/safe_lib.h)
       file(WRITE ${SAFEC_STUB_DIR}/safe_lib.h
[=[
/* Stub safe_lib.h for L1 unit test builds. */
#ifndef SAFE_LIB_H
#define SAFE_LIB_H
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif /* SAFE_LIB_H */
]=])
   endif()

   if (EVOC_TARGET STREQUAL "ON")
       set(DVB_SIM_TEST si/dvbsim_newTest.cpp)
       set(DVB_SIM_SOURCE ${SRC_FILE_OFFSET}/AppEngine/code/si/dvbsim_new.c)
       add_definitions(-DEVOC_TARGET_ENABLED)
   else()
       set(DVB_SIM_TEST si/dvbsimTest.cpp)
       set(DVB_SIM_SOURCE ${SRC_FILE_OFFSET}/AppEngine/code/si/dvbsim.c)
   endif ()

    add_definitions(
        -DLINT_ERRORS_ONLY=;
        -DLINT_RESTORE=;
        -DFEATURE_HDMI_CEC_SUPPORT
        -DFEATURE_PERIODIC_REBOOT
        -DENABLE_HDMI_CEC_SUPPORT
        -DFEATURE_EPGE_NVRAM_TLV_FORMAT
        -DEPGE_NVRAM_UPDATE_VERSION=1
        -DFEATURE_AMS
        -DFEATURE_XTV_TWO_STEP_INIT
        -DFEATURE_OPEN_APP_SUPPORT
        -DENABLE_REF_API_SUPPORT
        -DSAFEC_LIB_SUPPORT
        -DFEATURE_HDSUPPORT
        -DEPGE_NV_MAX_CS_APPLICABLE_PROFILES=10
        -DEPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH=20
        -DFEATURE_OPTIMIZED_SERVICE_LIST
        -DFEATURE_NGBH_SUPPORT
        -DEPGENGINE_CONFIG_STATISTIC_ENGINE
        -DFEATURE_AUTO_STANDBY_REBOOT
        -DENABLE_FP_MONITORING
        -DFEATURE_REPORT_STB_PUBLIC_IP)

   # Keep tests and their support sources on the same TMPFS configuration
   # without changing the real MHC client in this shared test executable.
   set_source_files_properties(
       channelsegmentation/csutilTest.cpp
       channelsegmentation/csutilNoTmpfsTest.cpp
       channelsegmentation/cscampaignTest.cpp
       channelsegmentation/csacquisitionTest.cpp
       channelsegmentation/csprofileTest.cpp
       ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/csutil_test_support.c
       ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/cscampaign_test_support.c
       ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/csprofile_test_support.c
       ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/csacquisition_test_support.c
       PROPERTIES COMPILE_DEFINITIONS FEATURE_TMPFS_SUPPORT)

   # Keep tests and their support sources on the same TMPFS configuration
   # without changing the real MHC client in this shared test executable.
   set_source_files_properties(
       channelsegmentation/csutilTest.cpp
       channelsegmentation/csutilNoTmpfsTest.cpp
       channelsegmentation/cscampaignTest.cpp
       channelsegmentation/csacquisitionTest.cpp
       channelsegmentation/csprofileTest.cpp
       ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/csutil_test_support.c
       ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/cscampaign_test_support.c
       ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/csprofile_test_support.c
       ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/csacquisition_test_support.c
       PROPERTIES COMPILE_DEFINITIONS FEATURE_TMPFS_SUPPORT)

   include_directories(
        ${EMPTY_HEADERS_INC_OFFSET}/projects/
        ${EMPTY_HEADERS_INC_OFFSET}/ciscosafec/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvser_inc_comp/mor/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/ucos_wrap/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/interactiveheaders/
        ${INC_FILE_OFFSET}/evo_middleware/engine/sdbm/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/LPS/include/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/nds_include/mor/
        ${INC_FILE_OFFSET}/evo_middleware/engine/psclite/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src/nvram/include/
        ${INC_FILE_OFFSET}/ciscosafec/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/include/
        ${INC_FILE_OFFSET}/evo_middleware/network/mhc_http_wrapper/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/sqlite/3_8_11/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/MHC_PARAMBAG/inc/
        ${INC_FILE_OFFSET}/evo_middleware/system/cmcf_evolution/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/nds/
        ${INC_FILE_OFFSET}/evo_middleware/network/service_provider/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/common/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/core/proxy/src/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/core/proxy/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/evo/server/src/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/inc/
        ${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/core/nwm/inc/
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/inc/
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/db/inc/
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/src/inc/
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/db/service/inc/
        ${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/packer/native/service/inc/
        ${INC_FILE_OFFSET}/ciscosafec/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/code/storage/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/code/channelsegmentation/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/code/recommendations/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/StatEngine/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/StatEngine/code/hp/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/StatEngine/code/seservices/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/navigator/inc
        ${INC_FILE_OFFSET}/evo_middleware/core/parambag/inc
        ${INC_FILE_OFFSET}/evo_middleware/engine/GIRGIT_MANAGER/inc
        ${INC_FILE_OFFSET}/evo_middleware/engine/DynamicLite/include
        ${INC_FILE_OFFSET}/evo_middleware/xtv/msp/msp_core/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/msp/Dep/HeaderFiles/common_utils/inc/
        ${MOCK_FILE_OFFSET}/AppEngine/
        ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/
        ${MOCK_FILE_OFFSET}/AppEngine/recommendations/
        ${MOCK_FILE_OFFSET}/AppEngine/si/
        ${MOCK_FILE_OFFSET}/ciscosafec/
        ${MOCK_FILE_OFFSET})



    set(TEST_FILES
        periodicrebootTest.cpp
        commercialiconTest.cpp
        epgadsTest.cpp
        hdmicecTest.cpp
        autostandbyTest.cpp
        mhcclientTest.cpp
        channelsegmentation/csprofileTest.cpp
        channelsegmentation/cscampaignTest.cpp
        channelsegmentation/channelsegmentationTest.cpp
        channelsegmentation/csacquisitionTest.cpp
        channelsegmentation/csutilTest.cpp
        channelsegmentation/csutilNoTmpfsTest.cpp
        recommendations/owrparserTest.cpp
        pmmTest.cpp
        statengineinitTest.cpp
        subscribermanagementTest.cpp
        ${DVB_SIM_TEST})

    # Retain only the subscription-management functions used by L1 tests,
    # avoiding link dependencies on the rest of the AppEngine module.
    set_source_files_properties(${SRC_FILE_OFFSET}/AppEngine/code/subscribermanagement.c
        PROPERTIES COMPILE_OPTIONS "-ffunction-sections;-fdata-sections")

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/AppEngine/code/periodicreboot.c
        ${SRC_FILE_OFFSET}/AppEngine/code/commercialicon.c
        ${SRC_FILE_OFFSET}/AppEngine/code/epgads.c
        ${SRC_FILE_OFFSET}/AppEngine/code/hdmicec.c
        ${MOCK_FILE_OFFSET}/AppEngine/autostandby_test_support.c
        ${SRC_FILE_OFFSET}/AppEngine/code/mhcclient/mhcclient.c
        ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/csprofile_test_support.c
        ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/cscampaign_test_support.c
        ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/channelsegmentation_test_support.c
        ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/csacquisition_test_support.c
        ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/csutil_test_support.c
        # The channel segmentation production sources (csacquisition.c,
        # csprofile.c, cscampaign.c, channelsegmentation.c) are compiled via the
        # *_test_support.c translation units above, which #include them so the
        # tests can reset module statics / redirect MHCCLIENT_* calls without
        # modifying the production source. They must NOT be listed here as well,
        # otherwise the same symbols would be defined twice at link time.
        ${SRC_FILE_OFFSET}/AppEngine/code/recommendations/code/owrparser.c
        ${SRC_FILE_OFFSET}/AppEngine/code/pmm.c
        ${SRC_FILE_OFFSET}/AppEngine/code/statengineinit.c
        ${SRC_FILE_OFFSET}/AppEngine/code/subscribermanagement.c
        ${DVB_SIM_SOURCE})

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/AppEngine/periodicreboot.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/commercialicon.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/epgads.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/hdmicec.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/autostandby.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/mhcclient.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/csprofile.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/cscampaign.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/channelsegmentation.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/channelsegmentation/csacquisition.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/recommendations/owrparser.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/pmm.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/statengineinit.cpp
        ${MOCK_FILE_OFFSET}/AppEngine/statengineinit_stubs.c
        ${MOCK_FILE_OFFSET}/AppEngine/si/dvbsim.cpp
        ${MOCK_FILE_OFFSET}/ciscosafec/ciscosafecMock.cpp)

    include(FetchContent)

    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip)

    FetchContent_MakeAvailable(googletest)

    add_executable(${This}
    ${TEST_FILES}
    ${SOURCE_FILES}
    ${MOCK_FILES})

    # Discard unused subscription-management sections and their dependencies.
    set_property(TARGET ${This} APPEND_STRING PROPERTY LINK_FLAGS
        " -Wl,--gc-sections")

    target_link_libraries(${This} PUBLIC
    gtest_main
    pthread
    gmock_main
    gmock)

    enable_testing()
