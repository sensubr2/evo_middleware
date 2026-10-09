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
#  File Name    :  CMakeLists.txt
#  Version      :
#  Type of file :  CMakefile
#  Description  :  Build script for MHC_ACM appstore L1 unit tests.
#                  Tests cover PR-delta behaviour in appcatalog.c:
#                    - CLIENT_GetTPListAppInfo() gate
#                    - ENGAPIAppBaseConvertAnsiTimeToAnsiTM() call
#                  Tests exercise AppCatalog_GetDiagnosticsInfo() (public).
#
#  NOTE: Keep this target's mocks/stubs in sync with external dependencies used by
#        engine/MHC_ACM/appstore/code/appcatalog.c.
#
##############################################################################
cmake_minimum_required(VERSION 3.8)

   set(This Evo_MHC_ACM_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 14)
   set(CMAKE_POSITION_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../evo_middleware/engine/)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)

   set(EMPTY_HEADERS
#       New dummy headers will get added here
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
       -DFEATURE_APPSTORE
       -DFEATURE_APPSTORE_HTTPDOWNLOAD
       -DFEATURE_AMS
       -DFEATURE_EPGE_NVRAM_TLV_FORMAT
       -DEPGE_NVRAM_UPDATE_VERSION=1
       -DFEATURE_HDMI_CEC_SUPPORT
       -DFEATURE_PERIODIC_REBOOT
       -DENABLE_HDMI_CEC_SUPPORT
       -DFEATURE_XTV_TWO_STEP_INIT
       -DFEATURE_OPEN_APP_SUPPORT
       -DENABLE_REF_API_SUPPORT
       -DSAFEC_LIB_SUPPORT
       -DFEATURE_HDSUPPORT
       -DFEATURE_OPTIMIZED_SERVICE_LIST
       -DFEATURE_NGBH_SUPPORT)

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
       ${INC_FILE_OFFSET}/evo_middleware/engine/iEngine/include/
       ${INC_FILE_OFFSET}/evo_middleware/engine/iEngine/code/ixml/include/
       ${INC_FILE_OFFSET}/evo_middleware/engine/MHC_ACM/appstore/include/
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
       ${INC_FILE_OFFSET}/evo_middleware/HAL/navigator/inc/
       ${INC_FILE_OFFSET}/evo_middleware/core/parambag/inc/
       ${INC_FILE_OFFSET}/evo_middleware/engine/GIRGIT_MANAGER/inc/
       ${MOCK_FILE_OFFSET}/MHC_ACM/
       ${MOCK_FILE_OFFSET}/ciscosafec/
       ${MOCK_FILE_OFFSET})

   set(TEST_FILES
       appcatalogTest.cpp
	   parsepaitTest.cpp)

   set(SOURCE_FILES
       ${SRC_FILE_OFFSET}/MHC_ACM/appstore/code/appcatalog.c
	   ${SRC_FILE_OFFSET}/MHC_ACM/appstore/code/parsepait.c)

   set(MOCK_FILES
       ${MOCK_FILE_OFFSET}/MHC_ACM/appcatalog.cpp
	   ${MOCK_FILE_OFFSET}/MHC_ACM/parsepait.cpp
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
