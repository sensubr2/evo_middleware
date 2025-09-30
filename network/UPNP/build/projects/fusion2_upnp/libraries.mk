#############################################################################
#  Copyright (c) 2009  : NDS
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in NDS Ltd. without
#  whose prior written permission its contents must not be published,adapted
#  or reproduced in any form or disclosed or issued to any third party.
##############################################################################
#
#  File Name    :  libraries.mk
#  Version      :
#  Type of file :  makefile
#  Description  :  This file is included by the files 'process.mk' and
#                  'library.mk'.
#
#                  In the makefile for a process or library, the required
#                  'input' libraries are identified by the variable
#                  'COMPONENT_SOURCE_LIBRARIES'. This file
#                  (libraries.mk) is used to build the libraries if
#                  required.
#
# RULE:
# Do not use spaces in the name of a library!
#
##############################################################################
#
#  Modification History
#  --------------------
#  KHarper 23/Sep/05 If there is a libraries.mk in the project directory
#                    it will be included, and the information for libraries in
#                    this file ($(NDS_ROOT)/libraries.mk) will not be used.
#
#                    Also, if a component makefile defines
#                    COMPONENT_SOURCE_LIBRARIES, include a local
#                    libraries.mk if it exists.
#
# $Revision: 1.1 $$Author: smartienne $$Date: 2007/11/05 15:47:29 $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
# COMPONENT_SOURCE_LIBRARIES:           A space separated list of
#                                       library names.
##############################################################################

#LIBRARIES_SNAPSHOT_DIR:=

## Build dependencies ##

## Build local sub-components

LIBRARIES_DIR_upnp:= misc_libraries/upnp/src
LIBRARIES_OUTDIR_upnp:= misc_libraries/upnp/src

#LIBRARIES_DIR_ml_upnp_mock := misc_libraries/upnp/mock
#LIBRARIES_OUTDIR_ml_upnp_mock := misc_libraries/upnp/src
LIBRARIES_DIR_upnp_mock := misc_libraries/upnp/mock/upnp
LIBRARIES_OUTDIR_upnp_mock := misc_libraries/upnp/upnp

LIBRARIES_DIR_upnp_tests:= misc_libraries/upnp/test
LIBRARIES_OUTDIR_upnp_tests:= misc_libraries/upnp/test

LIBRARIES_DIR_systemcommon:= system_libraries/systemcommon/src
LIBRARIES_OUTDIR_systemcommon:= system_libraries/systemcommon/src

LIBRARIES_DIR_systemtime:= system_libraries/systemtime/src
LIBRARIES_OUTDIR_systemtime:= system_libraries/systemtime/src

LIBRARIES_DIR_systemlang:= system_libraries/systemlang/src
LIBRARIES_OUTDIR_systemlang:= system_libraries/systemlang/src

LIBRARIES_DIR_systemconfig:= system_libraries/systemconfig/src
LIBRARIES_OUTDIR_systemconfig:= system_libraries/systemconfig/src

LIBRARIES_DIR_systemstring:= system_libraries/systemstring/src
LIBRARIES_OUTDIR_systemstring:= system_libraries/systemstring/src

LIBRARIES_DIR_zlib:= misc_libraries/zlib/src
LIBRARIES_OUTDIR_zlib:= misc_libraries/zlib/src

LIBRARIES_DIR_systemutil:= system_libraries/systemutil/src
LIBRARIES_OUTDIR_systemutil:= system_libraries/systemutil/src

LIBRARIES_DIR_systemalarm:= system_libraries/systemalarm/src
LIBRARIES_OUTDIR_systemalarm:= system_libraries/systemalarm/src

LIBRARIES_DIR_diag_log:= system_libraries/diag/src/log/src
LIBRARIES_OUTDIR_diag_log:= system_libraries/diag/src/log/src
LIBRARIES_DIR_diag_svr:= system_libraries/diag/src/server/src
LIBRARIES_OUTDIR_diag_svr:= system_libraries/diag/src/server/src

LIBRARIES_DIR_memman:= system_libraries/memman/src
LIBRARIES_OUTDIR_memman:= system_libraries/memman/src


## Build tests

LIBRARIES_DIR_tools_cunit := tests/CUnit-2.0-2
LIBRARIES_OUTDIR_tools_cunit  := tools/lib/cunit

