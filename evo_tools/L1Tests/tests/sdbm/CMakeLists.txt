##############################################################################
# Copyright (c) Synamedia Limited 2026
#
# P R O P R I E T A R Y    &    C O N F I D E N T I A L
##############################################################################
cmake_minimum_required(VERSION 3.8)

set(This Evo_sdbm_Test)

project(${This} C CXX)

set(CMAKE_C_STANDARD 99)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(SRC_FILE_OFFSET ../../../../engine)
set(INC_FILE_OFFSET ../../../../..)
set(MOCK_FILE_OFFSET ../../../mocks)
set(EMPTY_HEADERS_INC_OFFSET ../../headers)

add_definitions(
    -D_in_=
    -D_out_=
    -DFEATURE_ALL
    -DEPGE_NV_MAX_NUM_USERS=4
    -DEPGE_NV_MAX_BLOCKED_SERVICES=50
    -DEPGE_NV_MAX_GENRE_INFO_LENGTH=32
    -DEPGE_NV_MAX_FAV_SERVICES=50
    -DEPGE_NV_MAX_CLOUD_PROFILE_ID_SIZE=64
    -DEPGE_NV_MAX_AVATAR_FILE_NAME=256
    -DEPGE_NV_MAX_AVATAR_ID=32
    -DEPGE_NV_BT_ADAPTER_DEVICE_ADDRESS_LENGTH=18
    -DEPGE_NV_MAX_DAI_PAM_LENGTH=64
    -DEPGE_NV_MAX_NUANCE_APPID_SIZE=128
    -DEPGE_NV_MAX_NUANCE_APPKEY_SIZE=128
    -DEPGE_NV_MAX_DRM_DOMAIN_ID_LENGTH=128
    -DEPGE_NV_MAX_HOUSEHOLD_ID_LENGTH=64
    -DEPGE_NV_MAX_WIFI_AP_SSID_SIZE=64
    -DEPGE_NV_MAX_WIFI_AP_PWD_SIZE=64
    -DEPGE_NV_MAX_OAUTH_CLIENT_ID_SIZE=128
    -DEPGE_NV_MAX_OAUTH_ACCESS_TOKEN_SIZE=256
    -DEPGE_NV_MAX_RTN_SIZE=64
    -DEPGE_NV_MAX_NOSIGNAL_DESC_DATA_LENGTH=256
    -DEPGE_NV_MAX_CS_APPLICABLE_PROFILES=10
)

include_directories(
    ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
    ${INC_FILE_OFFSET}/evo_middleware/HAL/ucos_wrap/inc/
    ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/
    ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
    ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include/
    ${INC_FILE_OFFSET}/evo_middleware/xtv/xinc/
    ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvser_inc_comp/mor/
    ${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/include/
    ${INC_FILE_OFFSET}/evo_middleware/engine/psclite/inc/
    ${INC_FILE_OFFSET}/evo_middleware/engine/interactiveheaders/
    ${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/include/
    ${INC_FILE_OFFSET}/evo_middleware/engine/sdbm/include/
    ${INC_FILE_OFFSET}/evo_middleware/engine/sdbm/src/include/
    ${EMPTY_HEADERS_INC_OFFSET}/projects/
    ${EMPTY_HEADERS_INC_OFFSET}
    ${MOCK_FILE_OFFSET}/sdbm/
    ${MOCK_FILE_OFFSET}
)

set(TEST_FILES
    sdbm_batdbTest.cpp
)

set(SOURCE_FILES
    ${SRC_FILE_OFFSET}/sdbm/src/code/sdbm_batdb.c
)

# L1-only test hook: compile sdbm_batdb.c with `static=` so all static symbols
# in that file become visible to test code for BAT state seeding.
set_source_files_properties(${SOURCE_FILES} PROPERTIES
    COMPILE_DEFINITIONS static=
)

set(MOCK_FILES
    ${MOCK_FILE_OFFSET}/sdbm/sdbm_batdbMock.cpp
)

include(FetchContent)

FetchContent_Declare(googletest
    URL https://github.com/google/googletest/archive/609281088cfefc76f9d0ce82e1ff6c30cc3591e5.zip)

FetchContent_MakeAvailable(googletest)

add_executable(${This}
    ${TEST_FILES}
    ${SOURCE_FILES}
    ${MOCK_FILES}
)

target_link_libraries(${This} PUBLIC
    gtest_main
    pthread
    gmock_main
    gmock
)

target_link_options(${This} PRIVATE
    -Wl,--allow-multiple-definition
    -Wl,--unresolved-symbols=ignore-all
)

enable_testing()
