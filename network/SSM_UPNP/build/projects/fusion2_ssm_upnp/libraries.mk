#############################################################################
#  Copyright (c) 2005  : NDS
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
# $Revision: 1.50 $$Author: gardnerd $$Date: 2005/11/04 15:47:29 $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
# COMPONENT_SOURCE_LIBRARIES:           A space separated list of
#                                       library names.
##############################################################################

LIBRARIES_DIR_diag_log := system_libraries/diag/src/log/src
LIBRARIES_DIR_diag_svr := system_libraries/diag/src/server/src
LIBRARIES_DIR_memman := system_libraries/memman/src
LIBRARIES_DIR_systemitc := system_libraries/systemitc/src
LIBRARIES_DIR_systemutil := system_libraries/systemutil/src

LIBRARIES_DIR_SSM_UPNP := common_middleware/ssm_upnp
LIBRARIES_DIR_SSM_UPNP_CMC := common_middleware/ssm_upnp/src
LIBRARIES_DIR_SSM_UPNP_TEST := common_middleware/ssm_upnp/test

LIBRARIES_DIR_upnp_mock := misc_libraries/upnp/mock/upnp/src
LIBRARIES_DIR_ml_http_mock := misc_libraries/http/mock

LIBRARIES_DIR_systemconfig := system_libraries/systemconfig/src

LIBRARIES_DIR_SYSINIT_CLIENT := system_control_and_diagnostics/sysinit/src/client

LIBRARIES_DIR_SYSINIT_SERVER := system_control_and_diagnostics/sysinit/src/server

LIBRARIES_DIR_power_helper := ../projects/fusion2/helper_libraries/power_helper/src

LIBRARIES_DIR_systemstring := system_libraries/systemstring/src

LIBRARIES_DIR_systemlang := system_libraries/systemlang/src

LIBRARIES_DIR_zlib := misc_libraries/zlib/src

LIBRARIES_DIR_tools_cunit := tests/CUnit-2.0-2
LIBRARIES_DIR_tools_expat := tests/expat-2.0.0
LIBRARIES_DIR_tools_scew := tests/scew-0.4.0

