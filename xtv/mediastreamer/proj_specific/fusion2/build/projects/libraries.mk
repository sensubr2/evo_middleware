#############################################################################
#  Copyright (C) 2005  : NDS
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
#MSM
LIBRARIES_MAKEDIR_msm := media_services/msm/src
LIBRARIES_OUTDIR_msm  := media_services/msm/src

#mediastreamer
LIBRARIES_MAKEDIR_mediastreamer := media_services/msm/src/mediastreamer
LIBRARIES_OUTDIR_mediastreamer  := media_services/msm/src/mediastreamer

#SYSTEMOBJECT
LIBRARIES_MAKEDIR_systemobject := system_libraries/systemobject/src
LIBRARIES_OUTDIR_systemobject  := system_libraries/systemobject/src

#SYSTEMLOCATOR
LIBRARIES_MAKEDIR_systemlocator := system_libraries/systemlocator/src
LIBRARIES_OUTDIR_systemlocator  := system_libraries/systemlocator/src

#SYSTEMLOCATOR
LIBRARIES_MAKEDIR_systemtime := system_libraries/systemtime/src
LIBRARIES_OUTDIR_systemtime  := system_libraries/systemtime/src

#SYSTEMUTIL
LIBRARIES_MAKEDIR_systemutil := system_libraries/systemutil/src 
LIBRARIES_OUTDIR_systemutil  := system_libraries/systemutil/src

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

# #STORAGE_HELPER (xstd.h)
# LIBRARIES_MAKEDIR_storage_helper_api := helper_libraries/storage_helper/src
# LIBRARIES_OUTDIR_storage_helper_api  := helper_libraries/storage_helper/lib

## libraries required for PVR functionality

LIBRARIES_MAKEDIR_metadata_temp := media_services/msm/xtv_temp/xtvser/metadata
LIBRARIES_OUTDIR_metadata_temp  := media_services/msm/xtv_temp/xtvser/metadata

LIBRARIES_MAKEDIR_rasphigh_temp := media_services/msm/xtv_temp/xtvser/rasphigh
LIBRARIES_OUTDIR_rasphigh_temp  := media_services/msm/xtv_temp/xtvser/rasphigh

LIBRARIES_MAKEDIR_xnsp := media_services/msm/xtv_temp/xtvser/xnsp
LIBRARIES_OUTDIR_xnsp  := media_services/msm/xtv_temp/xtvser/xnsp

LIBRARIES_MAKEDIR_hnr_stub := media_services/msm/mediastreamer_internal/simulators/hnr_stub
LIBRARIES_OUTDIR_hnr_stub  := media_services/msm/mediastreamer_internal/simulators/hnr_stub

LIBRARIES_MAKEDIR_nsl_stub := media_services/msm/mediastreamer_internal/simulators/nsl_stub
LIBRARIES_OUTDIR_nsl_stub  := media_services/msm/mediastreamer_internal/simulators/nsl_stub

LIBRARIES_MAKEDIR_osglue := media_services/msm/mediastreamer_internal/simulators/osglue
LIBRARIES_OUTDIR_osglue  := media_services/msm/mediastreamer_internal/simulators/osglue

LIBRARIES_MAKEDIR_sml_stub := media_services/msm/mediastreamer_internal/simulators/sml_stub
LIBRARIES_OUTDIR_sml_stub  := media_services/msm/mediastreamer_internal/simulators/sml_stub

LIBRARIES_MAKEDIR_smp_stub := media_services/msm/mediastreamer_internal/simulators/smp_stub
LIBRARIES_OUTDIR_smp_stub  := media_services/msm/mediastreamer_internal/simulators/smp_stub

LIBRARIES_MAKEDIR_f2_mdm_stub := media_services/msm/mediastreamer_internal/simulators/f2_mdm_stub
LIBRARIES_OUTDIR_f2_mdm_stub  := media_services/msm/mediastreamer_internal/simulators/f2_mdm_stub

LIBRARIES_MAKEDIR_f2_es_filter_proxy_stub := media_services/msm/mediastreamer_internal/simulators/f2_es_filter_proxy_stub
LIBRARIES_OUTDIR_f2_es_filter_proxy_stub  := media_services/msm/mediastreamer_internal/simulators/f2_es_filter_proxy_stub

LIBRARIES_MAKEDIR_verif_stub := media_services/msm/mediastreamer_internal/simulators/verif_stub
LIBRARIES_OUTDIR_verif_stub  := media_services/msm/mediastreamer_internal/simulators/verif_stub

LIBRARIES_MAKEDIR_verif_cdi_glue := media_services/msm/mediastreamer_internal/simulators/verif_cdi_glue
LIBRARIES_OUTDIR_verif_cdi_glue  := media_services/msm/mediastreamer_internal/simulators/verif_cdi_glue

# the verifier has only an outdir, since it is prebuilt
LIBRARIES_OUTDIR_verifier  := yes_verifier

LIBRARIES_MAKEDIR_n3t008_stub := media_services/msm/mediastreamer_internal/simulators/n3t008_stub
LIBRARIES_OUTDIR_n3t008_stub  := media_services/msm/mediastreamer_internal/simulators/n3t008_stub

LIBRARIES_MAKEDIR_xtt448_stub := media_services/msm/mediastreamer_internal/simulators/xtt448_stub
LIBRARIES_OUTDIR_xtt448_stub  := media_services/msm/mediastreamer_internal/simulators/xtt448_stub

LIBRARIES_MAKEDIR_xtvfs_stub := media_services/msm/mediastreamer_internal/simulators/xtvfs_stub
LIBRARIES_OUTDIR_xtvfs_stub  := media_services/msm/mediastreamer_internal/simulators/xtvfs_stub

LIBRARIES_MAKEDIR_stbs_stubs := media_services/msm/mediastreamer_internal/simulators/stbs_stubs
LIBRARIES_OUTDIR_stbs_stubs := media_services/msm/mediastreamer_internal/simulators/stbs_stubs

LIBRARIES_MAKEDIR_CDL := cdl
LIBRARIES_OUTDIR_CDL  := cdl

## CAMM
LIBRARIES_MAKEDIR_camm := media_services/camm/src/
LIBRARIES_OUTDIR_camm := media_services/camm

LIBRARIES_MAKEDIR_camm_rpc_server := media_services/camm/src/rpc/server/src
LIBRARIES_OUTDIR_camm_rpc_server := media_services/camm/src/

LIBRARIES_MAKEDIR_camm_ipc_server:=media_services/camm/src/core/mci/ipc/server/src
LIBRARIES_OUTDIR_camm_ipc_server:=media_services/camm/src/core/mci/ipc/server/src

LIBRARIES_MAKEDIR_camm_util:=media_services/camm/src/core/mci/common/src
LIBRARIES_OUTDIR_camm_util:=media_services/camm/src/core/mci/common/src


#msm libraries
include $(NDS_ROOT)/components/media_services/msm/src/msm_libraries.mk
#labrat libraries
include $(NDS_ROOT)/components/tests/labrat/src/lrt_libraries.mk
