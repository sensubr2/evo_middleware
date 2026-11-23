##############################################################################
# Copyright (c) Synamedia Limited 2026
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Ltd. without
#  whose prior written permission its contents must not be published, adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  CMakeLists.txt
#  Type of file :  CMakefile
#  Description  :  Build entry point for the epgengine L2 component tests.
#  Source files compiled: epgengver.c, nathdmicec.c, natvideoguard.c (see src.mk)
#  External dep mocks   : AppEngineCommonMock (ENGAPIHdmiCec* functions)
#  Hardcopy stubs       : nat.h, jni.h, version.h, natvideoguard_stub.h
#
##############################################################################

cmake_minimum_required(VERSION 3.8)

   set(This Evo_epgengine_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 17)
   # -ffunction-sections/-fdata-sections + -Wl,--gc-sections let the linker
   # discard unreferenced functions, so natsi.c's JNI entry points other
   # than NATSI_natGetPromoTextInfo (e.g. NATSI_natIntializeDVBService,
   # NATSI_natIntializeDVBServiceEx -- only reachable from Java/JNI, never
   # called by this C/C++ test code) are dropped along with their only
   # callers of NATSERVICEQUERY_SerialiseEPGServiceInfo/
   # NATDVBSTRINGUTIL_SerialiseDVBStringFromEngineDVBString. This avoids
   # mocking those two same-component epgengine functions in
   # epgengineSiMock, consistent with the same-component rule documented
   # in epgengineCommonMock.cpp.
   set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fprofile-arcs -ftest-coverage -ffunction-sections -fdata-sections")
   set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fprofile-arcs -ftest-coverage -ffunction-sections -fdata-sections")
   set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fprofile-arcs -ftest-coverage -Wl,--gc-sections")
   set(CMAKE_POSITION_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET  ../../../../../../evo_middleware/engine)
   set(INC_FILE_OFFSET  ../../../../..)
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
        epgengineTest.cpp
        epgengineDiagnosticsTest.cpp
        epgenginePromoTextTest.cpp
    )

    include(src.mk)

    set(MOCK_FILES
        # L2 testing: external dependency mocks only.
        # epgengine source files (nathdmicec.c, natvideoguard.c, epgengver.c)
        # are compiled directly (see src.mk).
        # AppEngineCommonMock provides ENGAPIHdmiCec* and ENGAPIVideoguard*
        # bridge functions called by the compiled source files.
        # epgengineCommonMock provides NATLOCATOR_* and Java* JNI utility
        # bridge functions from epgengine source files NOT compiled in src.mk.
        # core_4_0CommonMock provides APIMalloc/APIFree (needed by
        # mostvieweduserdata.c) -- epgengineCommonMock.cpp no longer
        # defines these itself, to avoid a "multiple definition" conflict
        # with core_4_0CommonMock.cpp in Evo_AppEngine_Test.
        ${MOCK_FILE_OFFSET}/AppEngine/AppEngineCommonMock.cpp
        ${MOCK_FILE_OFFSET}/epgengine/epgengineCommonMock.cpp
        ${MOCK_FILE_OFFSET}/core_4_0/core_4_0CommonMock.cpp
        # epgengineSiMock provides the DvbSim/DvbEim/OnSim/Favourites/
        # ServiceQuery/EITSchScanStore/System/XTVEIM/ChannelSegmentation
        # bridge functions called by natsi.c (compiled above, see src.mk),
        # needed for NATSI_natGetPromoTextInfo coverage (PR #1854).
        ${MOCK_FILE_OFFSET}/epgengine/epgengineSiMock.cpp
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
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/videoguard/natvideoguard.c
        PROPERTIES
        COMPILE_FLAGS "-include ${CMAKE_CURRENT_SOURCE_DIR}/natvideoguard_stub.h"
    )

    set_source_files_properties(
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/diagnostics/natdiagnostics.c
        PROPERTIES
        COMPILE_FLAGS "-include ${CMAKE_CURRENT_SOURCE_DIR}/natdiagnostics_stub.h"
    )

    set_source_files_properties(
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/core/mostvieweduserdata.c
        PROPERTIES
        COMPILE_FLAGS "-include ${CMAKE_CURRENT_SOURCE_DIR}/natmostvieweduserdata_stub.h"
    )

    set_source_files_properties(
        ${SRC_FILE_OFFSET}/epgengine/Native/code/natutil.c
        PROPERTIES
        COMPILE_FLAGS "-include ${CMAKE_CURRENT_SOURCE_DIR}/natutil_stub.h"
    )

    set_source_files_properties(
        ${SRC_FILE_OFFSET}/epgengine/Native/code/com/nds/epg/si/natsi.c
        PROPERTIES
        # -DNatEnv=void matches L1's natsi.cpp convention (NatEnv is never
        # dereferenced as a real JNIEnv by any mocked bridge function).
        # -DMCHAI_REAL_JNI_H supplies jni.h's conditional branch (see
        # jni.h) with the real production jni.h's path, used only for
        # this file because natsi.c (unlike nathdmicec.c/natvideoguard.c/
        # natdiagnostics.c) includes natdata_mchai.h, whose vm_defs.h
        # based jint/jlong/jobject/... typedefs would otherwise conflict
        # with jni.h's own plain-C fallback typedefs.
        COMPILE_FLAGS "-DNatEnv=void -DMCHAI_REAL_JNI_H=\\\"${INC_FILE_OFFSET}/evo_middleware/engine/MCHAI_VMENGINE/mchai/code/native/inc/jni.h\\\""
    )

    target_link_libraries(${This} PUBLIC
    gtest_main
    pthread
    gmock_main
    gmock)

    enable_testing()