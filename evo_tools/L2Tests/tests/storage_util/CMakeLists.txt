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
#  Description  :  Script to compile L2Test component CPP sources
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

   set(This Evo_storage_util_Test)

   project(${This} C CXX)

   set(CMAKE_C_STANDARD 99)
   set(CMAKE_CXX_STANDARD 17)
   set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CPOSITON_MAKE_INDEPENDENT_CODE ON)
   set(TEST_FILE_OFFSET ./)
   set(SRC_FILE_OFFSET ../../../../../../evo_middleware/engine)
   set(INC_FILE_OFFSET ../../../../..)
   set(MOCK_FILE_OFFSET ../../../L2Mocks)
   set(EMPTY_HEADERS_INC_OFFSET ../../headers)
   set(BASEDIR ${CMAKE_CURRENT_SOURCE_DIR}/../../headers)

    set(EMPTY_HEADERS_DIRS
         ${BASEDIR}/storage_util/
         ${BASEDIR}/safec/
         ${BASEDIR}/projects/)

   set(EMPTY_HEADERS
      ${BASEDIR}/storage_util/client.h
      ${BASEDIR}/projects/memcfg_project.h
      ${BASEDIR}/projects/nvcfg_project.h
      ${BASEDIR}/projects/stubs.h
   )

   set(SAFEC_HEADERS
      ${BASEDIR}/safec/safe_types.h
      ${BASEDIR}/safec/safe_lib_errno.h
      ${BASEDIR}/safec/safec_str_lib.h
      ${BASEDIR}/safec/safec_mem_lib.h
   )

   file(MAKE_DIRECTORY ${EMPTY_HEADERS_DIRS})

   if(NOT EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/${EMPTY_HEADERS_INC_OFFSET})
      message(FATAL_ERROR "${EMPTY_HEADERS_INC_OFFSET} do not exist")
   else()
   if (EMPTY_HEADERS)
       file(TOUCH ${EMPTY_HEADERS})
   endif()
   
   # Generate safec stub headers with minimal content (not checked into git)
   file(WRITE ${BASEDIR}/safec/safe_types.h
"#ifndef SAFE_TYPES_H
#define SAFE_TYPES_H
#include <stdint.h>
#include <stddef.h>
typedef int errno_t;
typedef size_t rsize_t;
#ifndef EOK
#define EOK 0
#endif
#ifndef ESNULLP
#define ESNULLP 400
#endif
#ifndef EINVAL
#define EINVAL 22
#endif
#ifndef RSIZE_MAX_STR
#define RSIZE_MAX_STR (4UL << 10)
#endif
#endif\n")
   
   file(WRITE ${BASEDIR}/safec/safe_lib_errno.h
"#ifndef SAFE_LIB_ERRNO_H
#define SAFE_LIB_ERRNO_H
#include \"safe_types.h\"
#endif\n")
   
   file(WRITE ${BASEDIR}/safec/safec_str_lib.h
"#ifndef SAFEC_STR_LIB_H
#define SAFEC_STR_LIB_H
#include \"safe_types.h\"
errno_t strcpy_s(char *dest, rsize_t dmax, const char *src);
errno_t strncpy_s(char *dest, rsize_t dmax, const char *src, rsize_t slen);
errno_t strcat_s(char *dest, rsize_t dmax, const char *src);
errno_t strncat_s(char *dest, rsize_t dmax, const char *src, rsize_t slen);
errno_t strcmp_s(const char *s1, rsize_t s1max, const char *s2, int *indicator);
errno_t strncmp_s(const char *s1, rsize_t s1max, const char *s2, rsize_t n, int *indicator);
#endif\n")
   
   file(WRITE ${BASEDIR}/safec/safec_mem_lib.h
"#ifndef SAFEC_MEM_LIB_H
#define SAFEC_MEM_LIB_H
#include \"safe_types.h\"
errno_t memcpy_s(void *dest, rsize_t dmax, const void *src, rsize_t slen);
errno_t memmove_s(void *dest, rsize_t dmax, const void *src, rsize_t slen);
errno_t memset_s(void *dest, rsize_t dmax, int ch, rsize_t count);
#endif\n")
   
   endif()

    include(defines.mk)

    include(include.mk)

    set(TEST_FILES
	    global_vars.cpp
       storage_utilTest.cpp
       )

    include(src.mk)
	
    set(MOCK_FILES
	    # L2 testing: Include only external dependency mocks
	    # storage_util source files are compiled directly (see src.mk)
	    ${MOCK_FILE_OFFSET}/core_4_0/core_4_0CommonMock.cpp
		${MOCK_FILE_OFFSET}/core_4_0/Client_CfgCommonMock.cpp
		${MOCK_FILE_OFFSET}/ciscosafec/ciscosafecCommonMock.cpp
		${MOCK_FILE_OFFSET}/ucos_wrap/ucos_wrapCommonMock.cpp
		${MOCK_FILE_OFFSET}/HDI_CDI_SHIM_2_0/HDI_CDI_SHIM_2_0CommonMock.cpp
      ${MOCK_FILE_OFFSET}/casm/casmCommonMock.cpp
      ${MOCK_FILE_OFFSET}/AppEngine/AppEngineClientdefMock.cpp
		# Note: AppEngineCommonMock has heavy dependencies (natdata.h, etc.) and cannot be included
		# STORAGE functions are provided as simple stubs in global_vars.cpp
		#${MOCK_FILE_OFFSET}/casm/casmCommonMock.cpp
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
