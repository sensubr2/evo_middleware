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

LIBRARIES_MAKEDIR_systemobject := infrastructure/systemobject/src
LIBRARIES_OUTDIR_systemobject  := infrastructure/systemobject/src

LIBRARIES_MAKEDIR_systemlocator := infrastructure/systemlocator/src
LIBRARIES_OUTDIR_systemlocator  := infrastructure/systemlocator/src

LIBRARIES_MAKEDIR_memman := misc_libraries/memman/src
LIBRARIES_OUTDIR_memman  := misc_libraries/memman/src

LIBRARIES_MAKEDIR_diag_src := misc_libraries/diag/src
LIBRARIES_OUTDIR_diag_src  := misc_libraries/diag/src

LIBRARIES_MAKEDIR_diag_itc := misc_libraries/diag/src/itc
LIBRARIES_OUTDIR_diag_itc  := misc_libraries/diag/src/itc
\
## Build local sub-components

LIBRARIES_MAKEDIR_mediastreamer := media_services/msm/src/mediastreamer
LIBRARIES_OUTDIR_mediastreamer  := media_services/msm/src/mediastreamer

LIBRARIES_MAKEDIR_metadata := media_services/msm/xtv_temp/xtvser/metadata
LIBRARIES_OUTDIR_metadata  := media_services/msm/xtv_temp/xtvser/metadata

LIBRARIES_MAKEDIR_rasphigh := media_services/msm/xtv_temp/xtvser/rasphigh
LIBRARIES_OUTDIR_rasphigh  := media_services/msm/xtv_temp/xtvser/rasphigh

LIBRARIES_MAKEDIR_xdebug := media_services/msm/xtv_temp/xtvser/xdebug
LIBRARIES_OUTDIR_xdebug  := media_services/msm/xtv_temp/xtvser/xdebug

LIBRARIES_MAKEDIR_xosglue := media_services/msm/xtv_temp/xtvser/xosglue
LIBRARIES_OUTDIR_xosglue  := media_services/msm/xtv_temp/xtvser/xosglue

LIBRARIES_MAKEDIR_xutils := media_services/msm/xtv_temp/xtvser/xutils
LIBRARIES_OUTDIR_xutils  := media_services/msm/xtv_temp/xtvser/xutils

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

LIBRARIES_MAKEDIR_verif_stub := media_services/msm/mediastreamer_internal/simulators/verif_stub
LIBRARIES_OUTDIR_verif_stub  := media_services/msm/mediastreamer_internal/simulators/verif_stub

LIBRARIES_MAKEDIR_xtt448_stub := media_services/msm/mediastreamer_internal/simulators/xtt448_stub
LIBRARIES_OUTDIR_xtt448_stub  := media_services/msm/mediastreamer_internal/simulators/xtt448_stub

LIBRARIES_MAKEDIR_xtvfs_stub := media_services/msm/mediastreamer_internal/simulators/xtvfs_stub
LIBRARIES_OUTDIR_xtvfs_stub  := media_services/msm/mediastreamer_internal/simulators/xtvfs_stub

LIBRARIES_MAKEDIR_xi64_stub := media_services/msm/mediastreamer_internal/simulators/xi64_stub
LIBRARIES_OUTDIR_xi64_stub  := media_services/msm/mediastreamer_internal/simulators/xi64_stub

LIBRARIES_MAKEDIR_stbs_stubs := media_services/msm/mediastreamer_internal/simulators/stbs_stubs
LIBRARIES_OUTDIR_stbs_stubs := media_services/msm/mediastreamer_internal/simulators/stbs_stubs

LIBRARIES_MAKEDIR_f2_mdm_stub := media_services/msm/mediastreamer_internal/simulators/f2_mdm_stub
LIBRARIES_OUTDIR_f2_mdm_stub := media_services/msm/mediastreamer_internal/simulators/f2_mdm_stub

LIBRARIES_MAKEDIR_msm_test := media_services/msm/test/
LIBRARIES_OUTDIR_msm_test  := media_services/msm/test/


