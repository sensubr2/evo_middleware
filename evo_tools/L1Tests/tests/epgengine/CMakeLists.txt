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

   set(This Evo_epgengine_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CPOSITON_MAKE_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/engine/)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)
   set(BASEDIR ${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET})

   message("Current source directory IS: ${CMAKE_CURRENT_SOURCE_DIR}")

   set(EMPTY_HEADERS_DIRS
        ${BASEDIR}/epgengine/
        ${BASEDIR}/projects/)

   set(EMPTY_HEADERS
        ${BASEDIR}/epgengine/nat.h
        ${BASEDIR}/epgengine/applog.h
        ${BASEDIR}/epgengine/elog.h
        ${BASEDIR}/epgengine/appdebug.h
        ${BASEDIR}/projects/nvcfg_project.h
        ${BASEDIR}/projects/memcfg_project.h)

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

    add_definitions(
        -DFEATURE_HDMI_CEC_SUPPORT
        -DFEATURE_EPGE_NVRAM_TLV_FORMAT
        -DEPGE_NVRAM_UPDATE_VERSION=1
        -DFEATURE_OPTIMIZED_SERVICE_LIST=1
        -DFEATURE_CHANNEL_SEGMENTATION=1
        -DFEATURE_FP_MONITORING
        -DNATEXPORT=extern
        -DNATCALL= 
        -DNatEnv=void)

   include_directories(
        ${EMPTY_HEADERS_INC_OFFSET}/projects/
        ${EMPTY_HEADERS_INC_OFFSET}/epgengine/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/Graphics/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/interactiveheaders/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/psclite/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvser_inc_comp/mor/
        ${INC_FILE_OFFSET}/evo_middleware/engine/sdbm/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/LPS/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/include/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/nds_include/mor/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/dc_utils/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/core/qrcode/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/epg/si/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/epg/hdmicec/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/epg/appbase/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/epg/servicequery/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MCHAI_VMENGINE/mchai/code/native/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/msp/Dep/HeaderFiles/ucos/inc/
        # Paths required to resolve includes in natdiagnostics.c that are
        # guarded by the stub (nathd.h, natutil.h, nattransportstream.h) or
        # compile stand-alone (gimtypes.h, gimapi.h, gimloggerutil.h).
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/epg/system/hd/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/epg/system/
        ${INC_FILE_OFFSET}/evo_middleware/engine/GIRGIT_MANAGER/inc/
		${INC_FILE_OFFSET}/evo_middleware/HAL/navigator/inc
        ${INC_FILE_OFFSET}/evo_middleware/core/MHC_PARAMBAG/inc/
        # natvideoguard.c own dependency paths (fpmonitor.h/videoguard.h/appbase.h
        # live under AppEngine/include which is already on the path above).
        ${MOCK_FILE_OFFSET}/epgengine/si/
        ${MOCK_FILE_OFFSET}/epgengine/qrcode/
        ${MOCK_FILE_OFFSET}/epgengine/hdmicec/
        ${MOCK_FILE_OFFSET}/epgengine/diagnostics/
        ${MOCK_FILE_OFFSET}/epgengine/videoguard/
        ${MOCK_FILE_OFFSET}/epgengine/mostvieweduserdata/
        ${MOCK_FILE_OFFSET})

    set(TEST_FILES
        si/natsiTest.cpp
        hdmicec/nathdmicecTest.cpp
        qrcode/natqrcodeTest.cpp
        diagnostics/natdiagnosticsTest.cpp
        videoguard/natvideoguardTest.cpp
        mostvieweduserdata/natmostvieweduserdataTest.cpp)

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/si/natsi.c
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/hdmicec/nathdmicec.c
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/core/qrcode/natqrcode.c
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/diagnostics/natdiagnostics.c
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/videoguard/natvideoguard.c
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/core/mostvieweduserdata.c)

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/epgengine/si/natsi.cpp
        ${MOCK_FILE_OFFSET}/epgengine/hdmicec/nathdmicec.cpp
        ${MOCK_FILE_OFFSET}/epgengine/qrcode/natqrcode.cpp
        ${MOCK_FILE_OFFSET}/epgengine/diagnostics/natdiagnostics.cpp
        ${MOCK_FILE_OFFSET}/epgengine/videoguard/natvideoguard.cpp
        ${MOCK_FILE_OFFSET}/epgengine/mostvieweduserdata/natmostvieweduserdata.cpp)

    include(FetchContent)

    FetchContent_Declare(googletest
        URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip)

    FetchContent_MakeAvailable(googletest)

    add_executable(${This}
    ${TEST_FILES}
    ${SOURCE_FILES}
    ${MOCK_FILES})

    # Force include natQrCode.h stub for qrcode source file to provide all necessary definitions
    # This header provides complete type definitions and JNI macro stubs for testing
    set_source_files_properties(
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/core/qrcode/natqrcode.c
        PROPERTIES
        COMPILE_FLAGS "-include ${CMAKE_CURRENT_SOURCE_DIR}/${MOCK_FILE_OFFSET}/epgengine/qrcode/natQrCode.h"
    )

    set_source_files_properties(
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/hdmicec/nathdmicec.c
        PROPERTIES
        COMPILE_FLAGS "-include ${CMAKE_CURRENT_SOURCE_DIR}/${MOCK_FILE_OFFSET}/epgengine/hdmicec/nathdmicec_stub.h"
    )

    # Force include natdiagnostics_stub.h for the diagnostics source file.
    # The stub provides all heavy-header type definitions and blocks
    # headers that cannot be compiled in this environment.
    # natdiagnostics_macros_fixup.h is included second to replace the
    # 4-arg NAT_SET_LONG_LO/HI stub definitions with variadic no-ops
    # that also accept the 2-arg calling convention used in the source.
    set_source_files_properties(
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/diagnostics/natdiagnostics.c
        PROPERTIES
        COMPILE_FLAGS "-include ${CMAKE_CURRENT_SOURCE_DIR}/${MOCK_FILE_OFFSET}/epgengine/diagnostics/natdiagnostics_stub.h -include ${CMAKE_CURRENT_SOURCE_DIR}/${MOCK_FILE_OFFSET}/epgengine/diagnostics/natdiagnostics_macros_fixup.h"
    )

    set_source_files_properties(
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/diagnostics/natdiagnostics.c
        ${CMAKE_CURRENT_SOURCE_DIR}/diagnostics/natdiagnosticsTest.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/${MOCK_FILE_OFFSET}/epgengine/diagnostics/natdiagnostics.cpp
        PROPERTIES
        COMPILE_DEFINITIONS FEATURE_REPORT_STB_PUBLIC_IP
    )

    # Force include natvideoguard_stub.h for the videoguard source file.
    # The stub blocks natvideoguard.c's very heavy header dependency
    # chain (apitype.h, apisvm.h, videoguard.h, appbase.h, ...) via
    # their include guards and provides the minimal type/macro
    # definitions needed to compile the whole translation unit. Only
    # the FEATURE_FP_MONITORING additions (NATVIDEOGUARD_natSetFPSanctionOSDListener,
    # NotifyJava_FPSanctionOSD, NATVIDEOGUARD_natFPMonitorClearSanctionState)
    # are exercised by the L1 tests.
    set_source_files_properties(
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/videoguard/natvideoguard.c
        PROPERTIES
        COMPILE_FLAGS "-include ${CMAKE_CURRENT_SOURCE_DIR}/${MOCK_FILE_OFFSET}/epgengine/videoguard/natvideoguard_stub.h"
    )

    # Force include natmostvieweduserdata_stub.h for the mostvieweduserdata
    # source file. The stub blocks its heavy header dependency chain
    # (apitype.h, apisvm.h, appbase.h, videoguard.h, storage_api.h, ...)
    # via their include guards and provides the minimal type/macro
    # definitions needed to compile natGetChannelList and
    # natGetMostViewedInfo, the two functions exercised by the L1 tests.
    set_source_files_properties(
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/core/mostvieweduserdata.c
        PROPERTIES
        COMPILE_FLAGS "-include ${CMAKE_CURRENT_SOURCE_DIR}/${MOCK_FILE_OFFSET}/epgengine/mostvieweduserdata/natmostvieweduserdata_stub.h"
    )

    target_link_libraries(${This} PUBLIC
    gtest_main
    pthread
    gmock_main
    gmock)

    enable_testing()
