#############################################################################
#Copyright (c) Synamedia Limited 2025
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Limited without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
##############################################################################
#
#  File Name    :  CMakeLists.txt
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

   set(This Evo_logging_client_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CPOSITON_MAKE_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/cmaf/)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)


   if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET})
        message(FATAL_ERROR "${EMPTY_HEADERS_INC_OFFSET} do not exist")
   else()
   if (EMPTY_HEADERS)
        file(TOUCH ${EMPTY_HEADERS})
   endif ()
   endif()

   add_definitions(
        -DLINT_ERRORS_ONLY=;
        -DLINT_RESTORE=;
        -DENABLE_SAFEC_LIB_SUPPORT=1
		-DFEATURE_EPGE_NVRAM_TLV_FORMAT
		-DEPGE_NVRAM_UPDATE_VERSION=1
		-DCDI_IOCTL_DEFINITIONS=\"ioctl_magic.h\"
        -DEOK=0
        -D_in_=
        -D_out_=
        -DMEDIAPLAYER_MAX_URL_LENGTH=512
		-DMEDIAPLAYER_MAX_CHANNEL_NAME_LENGTH=64
		-DMEDIAPLAYER_MAX_EVENT_NAME_LENGTH=128
        -DMW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH=256 
        -DL1_TEST_BUILD=1)

   # Force compiler to prioritize stub headers over real ones
   # Using -iquote for local includes has higher priority
   add_compile_options(-iquote${EMPTY_HEADERS_INC_OFFSET}/logging_client)
   
   # Set custom compile flags for the source file to use stub headers
   set_source_files_properties(${SRC_FILE_OFFSET}/logging_client/media_event_logger.c
       PROPERTIES COMPILE_FLAGS "-I${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET}/logging_client")

   include_directories(
        BEFORE SYSTEM
        ${EMPTY_HEADERS_INC_OFFSET}/projects/
        ${MOCK_FILE_OFFSET}/logging_client/
        ${MOCK_FILE_OFFSET}/ciscosafec/
        ${MOCK_FILE_OFFSET}
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/system/cmcf_evolution/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/ucos_wrap/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/HDI_CDI_SHIM_2_0/code/common/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/CDI/include/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/nds/
        ${INC_FILE_OFFSET}/ciscosafec/include/
        ${INC_FILE_OFFSET}/evo_middleware/cmaf/logging_client/
		${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/include/
		${INC_FILE_OFFSET}/evo_middleware/xtv/xinc/
		${INC_FILE_OFFSET}/evo_middleware/xtv/xtvfs/export/
		${INC_FILE_OFFSET}/evo_middleware/xtv/rcm/export/
		${INC_FILE_OFFSET}/evo_middleware/xtv/xcatalog/export/mor/
		${INC_FILE_OFFSET}/evo_middleware/xtv/xpsched/export/
		${INC_FILE_OFFSET}/evo_middleware/xtv/deviceman/export/
		${INC_FILE_OFFSET}/evo_middleware/xtv/xsetup/export/
		${INC_FILE_OFFSET}/evo_middleware/xtv/xpvr/export/
		${INC_FILE_OFFSET}/evo_middleware/xtv/xclient/export/
		${INC_FILE_OFFSET}/evo_middleware/xtv/xutils/export/
		${INC_FILE_OFFSET}/evo_middleware/xtv/xutils_high/export/
		${INC_FILE_OFFSET}/evo_middleware/xtv/xinit/export/
		${INC_FILE_OFFSET}/evo_middleware/xtv/XTAG/export/
		${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include/
		${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
		${INC_FILE_OFFSET}/evo_middleware/security/casm/inc/
		${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/core/nwm/inc/
		${INC_FILE_OFFSET}/evo_middleware/engine/psclite/inc/
		${INC_FILE_OFFSET}/evo_middleware/engine/storage_util/include/
		${INC_FILE_OFFSET}/evo_middleware/engine/sdbm/include/
		${INC_FILE_OFFSET}/evo_middleware/engine/AppEngine/code/mediaplayer/include/
		${INC_FILE_OFFSET}/evo_middleware/metadata/data_provider/inc/
		${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/evo/server/inc/
		${INC_FILE_OFFSET}/evo_middleware/network/MH_VWS/src/platform/evo/server/src/inc/
		${INC_FILE_OFFSET}/evo_middleware/engine/LPS/include/
		${INC_FILE_OFFSET}/evo_middleware/engine/interactiveheaders/
		${INC_FILE_OFFSET}/evo_middleware/xtv/xcatalog/export/)

    set(TEST_FILES
        media_event_loggerTest.cpp)

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/logging_client/media_event_logger.c)

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/logging_client/media_event_logger.cpp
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

enable_testing()
