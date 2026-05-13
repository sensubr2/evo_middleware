##############################################################################
#Copyright (c) Synamedia Limited 2026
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
#  Description  :  Script to compile L1Test storage_util CPP sources
#                  and libraries into an executable.
#
##############################################################################
cmake_minimum_required(VERSION 3.8)

   set(This Evo_storage_util_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 17)
   set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_POSITION_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../engine)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)
   set(BASEDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../headers)

    set(EMPTY_HEADERS_DIRS
         ${BASEDIR}/storage_util/
         ${BASEDIR}/projects/
         ${BASEDIR}/ciscosafec/)

   set(EMPTY_HEADERS
      ${BASEDIR}/storage_util/client.h
      ${BASEDIR}/projects/memcfg_project.h
      ${BASEDIR}/projects/nvcfg_project.h
      ${BASEDIR}/projects/stubs.h
   )

   file(MAKE_DIRECTORY ${EMPTY_HEADERS_DIRS})

   if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET})
      message(FATAL_ERROR "${EMPTY_HEADERS_INC_OFFSET} do not exist")
   else()
   if (EMPTY_HEADERS)
       file(TOUCH ${EMPTY_HEADERS})
   endif()

   endif()

   # Generate stub ciscosafec headers (not in repo; generated at configure time).
   file(WRITE ${BASEDIR}/ciscosafec/safe_types.h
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

   file(WRITE ${BASEDIR}/ciscosafec/safe_lib_errno.h
[=[
/* Stub safe_lib_errno.h for L1 unit test builds. */
#ifndef SAFE_LIB_ERRNO_H
#define SAFE_LIB_ERRNO_H
#include "safe_types.h"
#define EOK 0
#endif /* SAFE_LIB_ERRNO_H */
]=])

   file(WRITE ${BASEDIR}/ciscosafec/safec_mem_lib.h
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

   file(WRITE ${BASEDIR}/ciscosafec/safec_str_lib.h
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

    add_definitions(
        -DEPGE_NVRAM_UPDATE_VERSION=1
        -DCDI_IOCTL_DEFINITIONS=\"ioctl_magic.h\"
        -DAPI=40
        -DMW_CORE
        -DNVRAM_MANAGER_SUPPORTED
        -DXTVSER_CONFIG_PROJECT_NCU
        -DPSC_LOCK_SUPPORT=1
        -DFEATURE_BOOKED_PROGRAMS_IN_NVRAM
        -DDIAG_DEBUG_LEVEL=0
        -DENABLE_STORAGE_UTIL_DBG
        -DSTORAGE_UTIL_DEBUG_LEVEL=0
        -DENABLE_CORE_DBG
        -DDEBUG
        -D_DEBUG
        -DFEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT
        -DENABLE_SAFEC_LIB_SUPPORT
        -DSAFEC_LIB_SUPPORT
        -DFEATURE_BISS
        -DFEATURE_HDSUPPORT=1
        -DFEATURE_GENERIC_QR_CODE_SUPPORT
        -DFEATURE_CALLER_ID_SUPPORT
        -DFEATURE_DU_TARGETING
        -DFEATURE_EPGE_NVRAM_MAPPER
        -DFEATURE_HDSUPPORT
        -DFEATURE_IP_SUPPORT
        -DFEATURE_OPTIMIZED_SERVICE_LIST
        -DFEATURE_IP_PDL
        -DFEATURE_PSTN_CALLBACK
        -DFEATURE_REMOTE_BOOKING
        -DFEATURE_ALL_SUBTITLING_SERVICES
        -DFEATURE_FFS
        -DFEATURE_GIRGIT_1_0
        -DFEATURE_GIRGIT_MANAGER
        -DFEATURE_PASSIVE_STANDBY
        -DFEATURE_PLUGGABLE_DEVICE
        -DFEATURE_AUTO_STANDBY
        -DFEATURE_SELECT_NETWORK_INTERFACE
        -DFEATURE_WIFI_USB_CLIENT_SUPPORT
        -DFEATURE_EPGE_INTERNAL_REMOTE_ACTION_SUPPORT
        -DFEATURE_GLOBAL_SEARCH
        -DFEATURE_UNIFIED_CONTENT_IDENTIFIER
        -DFEATURE_EPG_ADS
        -DFEATURE_ACCOUNT_BALANCE
        -DFEATURE_ENABLE_GROUP_HISTORY
        -DFEATURE_ENABLE_SUBSCRIPTION_HISTORY
        -DFEATURE_NGBH_SUPPORT
        -DENABLE_ADV_REMIND_SUPPORT
        -DFEATURE_TIME_BASED_BLOCK
        -DFEATURE_AUTO_EDID_SUPPORT
        -DFEATURE_DYNAMIC_CHANNEL_LISTING_USING_BOUQUET
        -DFEATURE_NW_USER_PREF_WITHOUT_REBOOT
        -DFEATURE_AUTO_FAVOURITES
        -DFEATURE_USB_XTVLITE
        -DFEATURE_DISABLE_TLV_SIGNATURE_SUPPORT
        -DEPGE_TLV_NVRAM_MAPPER
        -DFEATURE_EPGE_LEGACY_JAVA_NVRAM_MAPPER
        -DFEATURE_EPGE_NONJEPG_NVRAM_MAPPER
        -DFEATURE_WIFI_CLIENT_SUPPORT
        -DFEATURE_USB_ETHERNET_DONGLE
        -DFEATURE_JUNGO_USB
        -DFEATURE_SKIPPED_SERVICE
        -DFEATURE_IP_PDL_UNRESOLVED
        -DRETURN_PATH_SUPPORTED
        -DFEATURE_DU_TARGETING
        -DFEATURE_EPGE_NVRAM_TLV_FORMAT
        -DFEATURE_CORE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
        -DENABLE_VERIFIER_STATIC_NVRAM_AREA_SUPPORT
        -DFEATURE_MRDVR_SRS_CLIENT
        -DFEATURE_MEDIA_GATEWAY_CLIENT
        -DFEATURE_MULTI_IF_COEXISTENCE_SUPPORT
        -DFEATURE_RF_RCU_SUPPORT
        -DFEATURE_HOUSEHOLD_FILTER_ENABLED
        -DFEATURE_UPNP_MEDIARENDERER
        -DFEATURE_LNB_TYPE_MIGRATION_UNIVERSAL_TO_SUPERLNB
        -DENABLE_LP64_SUPPORT
        -DALIGN_WITH_OVP
        -DSYSTEMD_SUPPORT
        -DEPGE_NV_XTV_GENERAL_SETTINGS=1
        -DEPGE_NV_MAX_DOLBY_DIGITAL_SETTINGS=2
        -DEPGE_NV_MAX_ENTRY_POINTS=16
        -DEPGE_NV_MAX_BLOCKED_SERVICES=50
        -DEPGE_NV_MAX_FAV_SERVICES=50
        -DEPGE_NV_MAX_NUM_USERS=4
        -DEPGE_NV_NUM_CURRENCY_FORMAT=1
        -DEPGE_NV_MAX_EPG_BUFFER_SIZE=20
        -DEPGE_NV_MAX_LNB_CONFIG=4
        -DEPGE_NV_MAX_NETWORK_CONFIG=4
        -DEPGE_NV_MAX_NETWORK_INFO=4
        -DEPGE_NV_MAX_OTHER_NETWORK_SERVICES=0
        -DEPGE_NV_SCART_SETTINGS=1
        -DEPGE_NV_HD_SETTINGS=1
        -DEPGE_NV_SATCR_CONFIG=1
        -DEPGE_NV_MAX_AUDIO_PORTS=2
        -DEPGE_NV_MAX_AUTOSTANDBY_CONFIG=1
        -DEPGE_NV_MAX_BISS_WORDS=1
        -DEPGE_NV_NUM_DU_CFG=0
        -DEPGE_NV_CALLER_ID_CONFIG=0
        -DEPGE_NV_IP_CONFIG=1
        -DEPGE_NV_MAX_REMOTE_BOOKING=50
        -DEPGE_NV_PPC_CONFIG=1
        -DEPGE_NV_NUM_CARD_PPV_SLOT=50
        -DEPGE_NV_NUM_ALLOWED_SUBSCRIPTION_BOOKINGS=0
        -DEPGE_NV_USER_MONITORING_CONFIG=1
        -DEPGE_NV_NUM_HOME_TS_REF=0
        -DEPGE_NV_PIN_CONTROL_CONFIG=0
        -DEPGE_NV_MAX_SECONDARY_PIN_CONTROL=0
        -DEPGE_NV_MAX_NUMBER_OF_OCT_SERVER_INFO=1
        -DEPGE_NV_MAX_STORAGE_DEVICE=0
        -DEPGE_NV_MAX_THEME=0
        -DEPGE_NV_NUM_SCREENSAVER_SETTINGS=0
        -DEPGE_NV_STORAGE_DEVICE_CONTROL_CONFIG=0
        -DEPGE_NV_ENABLE_FRONT_END_TYPE=0
        -DEPGE_NV_PSB_CONFIG=1
        -DEPGE_NV_NUM_NIT_PASSPHRASE=0
        -DEPGE_NV_BAT_NUM_PASSPHRASE=0
        -DEPGE_NV_MAX_AUTO_FAV_SUPPRESSED_SERVICES=0
        -DEPGE_NV_MAX_AUTO_FAV_SUPPRESSED_GENRES=0
        -DEPGE_NV_RETURNPATH_CONFIG=1
        -DEPGE_NV_OVERRIDE_REGIONID_FROM_CARD=0
        -DEPGE_NV_NUM_USER_PROFILE=0
        -DEPGE_NV_NUM_STARTUP_SERVICE=1
        -DEPGE_NV_MAX_SEARCH_HISTORY_INFO=5
        -DEPGE_NV_ENABLE_SUBSCRIPTION_EXPIRY=1
        -DEPGE_NV_NUM_UPNP_DEVICE_CFG=1
        -DEPGE_NV_EPG_ADS_CONFIG=1
        -DEPGE_NV_ENABLE_GENERAL_SETTINGS_EX=1
        -DEPGE_NV_ENABLE_ACCOUNT_BALANCE_EX=1
        -DEPGE_NV_MAX_LOW_BALANCE_INFO=1
        -DEPGE_NV_MAX_BLOCKED_SERVICE_CATEGORIES=32
        -DEPGE_NV_MAX_DCSS_LNB_INFO=1
        -DEPGE_NV_MAX_ON_SCREEN_LANG=1
        -DEPGE_NV_MAX_NOSIGNAL_DESC_DATA_INFO=1
        -DEPGE_NV_MAX_PERIODIC_REBOOT_INFO=1
        -DEPGE_NV_MAX_CS_PROFILE_INFO=1
        -DEPGE_NV_NUM_TIME_BASED_BLOCK_CONFIG=2
        -DEPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE=1
        -DEPGE_NV_MAX_CS_PROFILE_INFO=1
        -DEPGE_NV_MAX_HDMI_CEC_SETTINGS=1
        -DEPGE_NV_MAX_TRANSPONDER_LIST_VERSION_INFO=1)

    include_directories(
        ./
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xinc
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvfs/export
        ${INC_FILE_OFFSET}/evo_middleware/xtv/rcm/export
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvser_inc_comp/mor
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/servmon/code
        ${INC_FILE_OFFSET}/evo_middleware/core/Graphics/services/code/
        ${INC_FILE_OFFSET}/evo_middleware/core/parambag/inc
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtv/include/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtv/xtvser/inc/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xstubs_CA/export/
        ${INC_FILE_OFFSET}/evo_middleware/security/verifier_api_comp/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/migration_fusion_playback/fusion_wrapper/inc/my_inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/msp/Dep/HeaderFiles/xtv/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/psclite/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/include
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src/nvram/include
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src/nvram/code/tlvmapper
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src/nvram/code
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src/nvram/code/nvmapper/include
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src/nvram/code/nvmapper/jepgnvmapper/legacy
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src/flash/include
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src/flash/code
        ${EMPTY_HEADERS_INC_OFFSET}/ciscosafec
        ${INC_FILE_OFFSET}/evo_middleware/HAL/ucos_wrap/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/common/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/CDI/include
        ${INC_FILE_OFFSET}/evo_middleware/system/ipc_fw/ipcutil/inc
        ${INC_FILE_OFFSET}/evo_middleware/system/ipc_fw/ipc/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/
        ${INC_FILE_OFFSET}/evo_middleware/system/cmcf_evolution/inc
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/code/storage/include
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/include
        ${INC_FILE_OFFSET}/evo_middleware/engine/interactiveheaders
        ${INC_FILE_OFFSET}/evo_middleware/engine/sdbm/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/LPS/include
        ${INC_FILE_OFFSET}/evo_middleware/metadata/gsa/inc
        ${INC_FILE_OFFSET}/evo_middleware/HAL/navigator/inc
        ${INC_FILE_OFFSET}/evo_middleware/engine/GIRGIT_MANAGER/inc
        ${INC_FILE_OFFSET}/evo_middleware/engine/MCHAI_VMENGINE/mchai/code/native/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/epg/appbase/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/dc_utils/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/core/si/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/epg/servicequery/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/code/metadata/include/
        ${INC_FILE_OFFSET}/VGV/inc
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/app/code
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/internal/inc
        ${INC_FILE_OFFSET}/build_system/components/DRMA/include/
        ${MOCK_FILE_OFFSET}/storage_util/
        ${MOCK_FILE_OFFSET}/core_4_0/
        ${MOCK_FILE_OFFSET}/ciscosafec/
        ${MOCK_FILE_OFFSET}/ucos_wrap/
        ${MOCK_FILE_OFFSET}/HDI_CDI_SHIM_2_0/
        ${MOCK_FILE_OFFSET}/casm/
        ${MOCK_FILE_OFFSET}/AppEngine/
        ${MOCK_FILE_OFFSET}
        ${EMPTY_HEADERS_INC_OFFSET}/projects/
        ${EMPTY_HEADERS_INC_OFFSET}/storage_util/
        ${EMPTY_HEADERS_INC_OFFSET})

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/storage_util/src/storage_api.c
    )

    set(TEST_FILES
        storage_apiTest.cpp
    )

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/storage_util/storage_apiMock.cpp
        ${MOCK_FILE_OFFSET}/storage_util/nvram_extra_stubs.c
        ${MOCK_FILE_OFFSET}/ciscosafec/ciscosafecMock.cpp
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
