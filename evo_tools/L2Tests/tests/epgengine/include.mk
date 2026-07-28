##############################################################################
# Copyright (c) Synamedia Limited 2026
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
##############################################################################
#
#  File Name    :  include.mk
#  Type of file :  CMake include-directory list
#  Description  :  Header search paths for the epgengine L2 test build.
#
#  Path groups:
#    ${TEST_FILE_OFFSET}          - hardcopy stubs: nat.h, jni.h, version.h
#    epgengine source includes    - nathdmicec.h and epgengine component headers
#    AppEngine includes           - hdmicec.h, appenglog.h, appbase.h, applog.h
#    Platform / API includes      - type.h, apitype.h, device.h, apisvm.h, etc.
#    Mock includes                - AppEngineCommonMock.h (ENGAPIHdmiCec* mocks)
#    Shared L2 empty headers      - projects/ stubs (memcfg_project.h, etc.)
#
##############################################################################

    file(GLOB_RECURSE EPGENGINE_NATIVE_HEADERS
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/*.h)

    set(EPGENGINE_NATIVE_INCLUDE_DIRS "")
    foreach(EPGENGINE_HEADER ${EPGENGINE_NATIVE_HEADERS})
        get_filename_component(EPGENGINE_HEADER_DIR ${EPGENGINE_HEADER} DIRECTORY)
        list(APPEND EPGENGINE_NATIVE_INCLUDE_DIRS ${EPGENGINE_HEADER_DIR})
    endforeach()
    list(REMOVE_DUPLICATES EPGENGINE_NATIVE_INCLUDE_DIRS)

    include_directories(
        ${TEST_FILE_OFFSET}
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/epg/hdmicec/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/epg/appbase/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/com/nds/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/
        ${INC_FILE_OFFSET}/evo_middleware/engine/epgengine/Native/code/dc_utils/
        ${INC_FILE_OFFSET}/evo_middleware/engine/MCHAI_VMENGINE/mchai/code/native/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/GIRGIT_RP/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/GIRGIT_MANAGER/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/code/storage/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/LPS/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/interactiveheaders/
        ${INC_FILE_OFFSET}/evo_middleware/engine/sdbm/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/psclite/inc/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/src/nvram/include/
        ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/ucos_wrap/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/parambag/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvser_inc_comp/mor/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtv/include/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/nds_include/mor/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/navigator/inc/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/inc/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/app/code/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/internal/inc/
        ${MOCK_FILE_OFFSET}/AppEngine/
        ${MOCK_FILE_OFFSET}/epgengine/
        ${MOCK_FILE_OFFSET}/core_4_0/
        ${MOCK_FILE_OFFSET}
        ${EMPTY_HEADERS_INC_OFFSET}/projects/
        ${EMPTY_HEADERS_INC_OFFSET}
        ${EPGENGINE_NATIVE_INCLUDE_DIRS}
    )

####################
# End of includes
####################
