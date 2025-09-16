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

#LIBRARIES_SNAPSHOT_DIR:=../../../../local/workspace/DIAGCTL_WS/components/
LIBRARIES_SNAPSHOT_DIR:=

# ## Build dependencies ##

#SYSTEMOBJECT
LIBRARIES_MAKEDIR_systemobject := system_libraries/systemobject/src
LIBRARIES_OUTDIR_systemobject  := system_libraries/systemobject/src

#SYSTEMLOCATOR
LIBRARIES_MAKEDIR_systemlocator := system_libraries/systemlocator/src
LIBRARIES_OUTDIR_systemlocator  := system_libraries/systemlocator/src

#MEMMAN
LIBRARIES_MAKEDIR_memman := system_libraries/memman/src
LIBRARIES_OUTDIR_memman  := system_libraries/memman/src

#DIAG_LOG
LIBRARIES_MAKEDIR_diag_log := system_libraries/diag/src/log/src
LIBRARIES_OUTDIR_diag_log := system_libraries/diag/log

#IPC
LIBRARIES_MAKEDIR_IPC_SERVER := system_libraries/ipc/src/server
LIBRARIES_OUTDIR_IPC_SERVER := system_libraries/ipc
LIBRARIES_MAKEDIR_IPC_CLIENT := system_libraries/ipc/src/client
LIBRARIES_OUTDIR_IPC_CLIENT := system_libraries/ipc
 
#SSM
LIBRARIES_MAKEDIR_SSM_CLIENT := system_resource_management/ssm/src/ssm_client
LIBRARIES_OUTDIR_SSM_CLIENT := system_resource_management/ssm
LIBRARIES_MAKEDIR_SSM_COMMON := system_resource_management/ssm/src/ssm_common
LIBRARIES_OUTDIR_SSM_COMMON := system_resource_management/ssm
LIBRARIES_MAKEDIR_SSM_SERVER := system_resource_management/ssm/src/ssm_server
LIBRARIES_OUTDIR_SSM_SERVER := system_resource_management/ssm

#SYSTEMCONFIG
LIBRARIES_MAKEDIR_systemconfig := system_libraries/systemconfig/src
LIBRARIES_OUTDIR_systemconfig  := system_libraries/systemconfig/src

#SYSTEMSTRING
LIBRARIES_MAKEDIR_systemstring := system_libraries/systemstring/src
LIBRARIES_OUTDIR_systemstring  := system_libraries/systemstring/src

#SYSTEMLANG
LIBRARIES_MAKEDIR_systemlang := system_libraries/systemlang/src
LIBRARIES_OUTDIR_systemlang  := system_libraries/systemlang/src

## Build local sub-components

LIBRARIES_MAKEDIR_msm := media_services/msm/src
LIBRARIES_OUTDIR_msm  := media_services/msm/src

LIBRARIES_MAKEDIR_mediastreamer := media_services/msm/src/mediastreamer
LIBRARIES_OUTDIR_mediastreamer  := media_services/msm/src/mediastreamer

LIBRARIES_MAKEDIR_metadata := media_services/msm/src/metadata
LIBRARIES_OUTDIR_metadata := media_services/msm/src/metadata

LIBRARIES_MAKEDIR_mfs := media_services/msm/src/mfs
LIBRARIES_OUTDIR_mfs := media_services/msm/src/mfs

LIBRARIES_MAKEDIR_xdebug := media_services/msm/src/mediastreamer/utilities/xdebug
LIBRARIES_OUTDIR_xdebug  := media_services/msm/src/mediastreamer/utilities/xdebug

LIBRARIES_MAKEDIR_xutils := media_services/msm/src/mediastreamer/utilities/xutils
LIBRARIES_OUTDIR_xutils  := media_services/msm/src/mediastreamer/utilities/xutils

LIBRARIES_MAKEDIR_xi64 := media_services/msm/src/mediastreamer/utilities/xi64
LIBRARIES_OUTDIR_xi64  := media_services/msm/src/mediastreamer/utilities/xi64

LIBRARIES_MAKEDIR_xosglue := media_services/msm/src/mediastreamer/utilities/xosglue
LIBRARIES_OUTDIR_xosglue  := media_services/msm/src/mediastreamer/utilities/xosglue

