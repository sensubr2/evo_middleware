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

   set(This EvoL1Test)

   message("Current source directory IS: ${CMAKE_CURRENT_SOURCE_DIR}")

   set(BASEDIR ${CMAKE_CURRENT_SOURCE_DIR}/headers)
   set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -fprofile-arcs -ftest-coverage")
   set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -fprofile-arcs -ftest-coverage")
   
   set(EMPTY_HEADERS_DIRS
        ${BASEDIR}
        ${BASEDIR}/core_4_0/
        ${BASEDIR}/projects/)

   set(EMPTY_HEADERS
        ${BASEDIR}/projects/nvcfg_project.h
        ${BASEDIR}/projects/memcfg_project.h
        ${BASEDIR}/projects/stubs.h
        ${BASEDIR}/projects/client.h)

   file(MAKE_DIRECTORY ${EMPTY_HEADERS_DIRS})

   file(GLOB_RECURSE EMPTY_HEADERS_AVAILABLE "${BASEDIR}/*")

   if (EMPTY_HEADERS_AVAILABLE)
       message("Skip already generated headers to avoid rebuild")
       list(REMOVE_ITEM EMPTY_HEADERS ${EMPTY_HEADERS_AVAILABLE})
   endif ()
   if (EMPTY_HEADERS)
       file(TOUCH ${EMPTY_HEADERS})
   endif ()

# Read the components names list from components.md file.
    file(READ "${CMAKE_CURRENT_SOURCE_DIR}/../components.md" COMPONENTS_CONTENT)
    string(REGEX REPLACE "\n" ";" COMPONENTS "${COMPONENTS_CONTENT}")

#Find the matching "COMPONENT" string value passed as command line argument
#from "COMPONENTS" list, if no match string found,throw error.

    list(FIND COMPONENTS "${COMPONENT}" COMPONENT_INDEX)
    if(COMPONENT_INDEX EQUAL -1)
        message(FATAL_ERROR "Unknown COMPONENT value: ${COMPONENT}.  It must be one of: ${COMPONENTS}")
    endif()

# Option to control whether utility scripts are run as part of the build.
# Set to OFF by default. Use -DRUN_UTILS_SCRIPTS=ON to skip running these scripts.
    option(RUN_UTILS_SCRIPTS "Run L1 Test coverage and code stats scripts" OFF)

# Now include subdirectory of docs and tests for matched "COMPONENT" string value.
    message("${COMPONENT} build is in progress...")
    add_subdirectory(tests/${COMPONENT})
# No Need to generate html from rst file.
#    add_subdirectory(docs)
    add_subdirectory(utils)
