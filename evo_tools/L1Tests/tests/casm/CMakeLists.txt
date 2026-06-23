##############################################################################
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
#  File Name    :  CMakeLists.txt
#  Version      :
#  Type of file :  CMakefile
#  Description  :  Script to compile L1Test casm component CPP
#                  sources and libraries into an executable.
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

   set(This Evo_casm_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CMAKE_POSITION_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/security/casm/core/code/)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)
   add_definitions(
        -DLINT_ERRORS_ONLY=;
        -DLINT_RESTORE=;
        -DCORE=40
        -DCI_SUPPORT
        -DENABLE_FP_MONITORING)

   include_directories(
        ${INC_FILE_OFFSET}/evo_middleware/HAL/hdi4/INC/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/inc/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/internal/inc/
        ${INC_FILE_OFFSET}/evo_middleware/security/casm/core/code/
        ${INC_FILE_OFFSET}/evo_middleware/HAL/ucos_wrap/inc/
        ${INC_FILE_OFFSET}/evo_middleware/xtv/xstubs_CA/export/
        ${INC_FILE_OFFSET}/evo_middleware/security/verifier_api_comp/
        ${INC_FILE_OFFSET}/evo_middleware/core/core_4_0/include/
        ${INC_FILE_OFFSET}/evo_middleware/core/api_4_0/inc/
        ${MOCK_FILE_OFFSET}/
        ${MOCK_FILE_OFFSET}/casm/)

   set(TEST_FILES
        fprntTest.cpp)

   set(SOURCE_FILES
        ${SRC_FILE_OFFSET}/fprnt.c)

   set(MOCK_FILES
        ${MOCK_FILE_OFFSET}/casm/fprnt.cpp)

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
