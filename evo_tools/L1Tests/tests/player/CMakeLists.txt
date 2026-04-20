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
#  Description  :  Script to compile L1Test Player component CPP sources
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

   set(This Evo_player_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CMAKE_POSITION_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/player/)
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

   add_definitions(
        -DLINT_ERRORS_ONLY=;
        -DLINT_RESTORE=;
        -DFEATURE_ANALYTICS_LOGGER=1
        -DAPI=40
        -DPLAYER_MAX_NUMBER_OF_CONTEXTS=2
        -DPLAYER_MAXIMUM_CLIENTS_SUPPORTED=10
        -DMAX_SESSIONS_PER_PLUGIN=4
        -DSAFEC_LIB_SUPPORT=1)

   # Force include stub xtvtypes.h to prevent compilation errors with missing types
   add_compile_options(-include ${CMAKE_CURRENT_SOURCE_DIR}/stubs/xtvtypes.h)

   include_directories(
        ${CMAKE_CURRENT_SOURCE_DIR}/stubs/
        ${EMPTY_HEADERS_INC_OFFSET}/
        ${EMPTY_HEADERS_INC_OFFSET}/projects/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/ucos_wrap/inc/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/nds_include/mor/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/FOS_INC/nds/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/navigator/inc/
        ${INC_FILE_OFFSET}/evo_middleware/player/uplayer/include/
        ${INC_FILE_OFFSET}/evo_middleware/player/uplayer/source/inc/
        ${INC_FILE_OFFSET}/evo_middleware/helper/content_util/inc/
        ${INC_FILE_OFFSET}/evo_middleware/helper/content_util/include/
        ${INC_FILE_OFFSET}/evo_middleware/helper/xdebug/inc/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include/
        ${INC_FILE_OFFSET}/evo_middleware/system/cmcf_evolution/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/msp/Dep/HeaderFiles/xtv/include/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/msp/Dep/HeaderFiles/xtv/xtvser/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xtvser_inc_comp/mor/
        ${INC_FILE_OFFSET}/ciscosafec/include/
        ${MOCK_FILE_OFFSET}/player/
        ${MOCK_FILE_OFFSET})

    set(TEST_FILES
        uplayerTest.cpp)

    set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/uplayer/source/src/uplayer.c)

    set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/player/uplayer.cpp)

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
