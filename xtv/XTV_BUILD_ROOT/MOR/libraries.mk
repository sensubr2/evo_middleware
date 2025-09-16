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
#  Author       :  Tim J Maltby
#  Type of file :  makefile
#  Description  :  This file has the propect specific library's. Either to build
#                  or are pre-built. It is called from the orginal libraries.mk
#
# RULE:
# Do not use spaces in the name of a library!
#
##############################################################################
#
#  Modification History
#  --------------------
#
# $Revision:   1.4  $$Author:   vinayv  $$Date:   Oct 10 2006 10:45:52  $
#
##############################################################################
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
# COMPONENT_SOURCE_LIBRARIES:           A space separated list of
#                                       library names.
##############################################################################


####################################################################################
#              XTV COMPONENTS                                                      #
####################################################################################

LIBRARIES_MAKEDIR_mediastreamer:=$(XTV_PATH)/xtvser/mediastreamer
LIBRARIES_OUTDIR_mediastreamer:=$(XTV_PATH)/xtvser/mediastreamer
LIBRARIES_INCDIR_mediastreamer:=$(XTV_PATH)/xtvser/mediastreamer/inc

LIBRARIES_MAKEDIR_smp_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/smp_stub
LIBRARIES_OUTDIR_smp_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/smp_stub
LIBRARIES_INCDIR_smp_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/smp_stub/inc

LIBRARIES_MAKEDIR_icdip_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/icdip_stub
LIBRARIES_OUTDIR_icdip_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/icdip_stub
LIBRARIES_INCDIR_icdip_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/icdip_stub/inc

LIBRARIES_MAKEDIR_core_mdm_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/core_mdm_stub
LIBRARIES_OUTDIR_core_mdm_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/core_mdm_stub
LIBRARIES_INCDIR_core_mdm_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/core_mdm_stub/inc

LIBRARIES_MAKEDIR_xi64_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xi64_stub
LIBRARIES_OUTDIR_xi64_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xi64_stub
LIBRARIES_INCDIR_xi64_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xi64_stub/inc

LIBRARIES_MAKEDIR_xtt448_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xtt448_stub
LIBRARIES_OUTDIR_xtt448_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xtt448_stub
LIBRARIES_INCDIR_xtt448_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xtt448_stub/inc

LIBRARIES_MAKEDIR_xtvfs_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xtvfs_stub
LIBRARIES_OUTDIR_xtvfs_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xtvfs_stub
LIBRARIES_INCDIR_xtvfs_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xtvfs_stub/inc

LIBRARIES_MAKEDIR_verif_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/verif_stub
LIBRARIES_OUTDIR_verif_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/verif_stub
LIBRARIES_INCDIR_verif_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/verif_stub/inc

LIBRARIES_MAKEDIR_osglue_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/osglue_stub
LIBRARIES_OUTDIR_osglue_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/osglue_stub
LIBRARIES_INCDIR_osglue_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/osglue_stub/inc

LIBRARIES_MAKEDIR_xmw_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xmw_stub
LIBRARIES_OUTDIR_xmw_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xmw_stub
LIBRARIES_INCDIR_xmw_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/xmw_stub/inc

LIBRARIES_MAKEDIR_n3t008_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/n3t008_stub
LIBRARIES_OUTDIR_n3t008_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/n3t008_stub
LIBRARIES_INCDIR_n3t008_stub:=$(XTV_PATH)/xtvser/mediastreamer/simulators/n3t008_stub/inc



# BGTASK common libs
LIBRARIES_MAKEDIR_bgtask := $(XTV_PATH)/xtvser/bgtask/src
LIBRARIES_OUTDIR_bgtask := $(XTV_PATH)/xtvser/bgtask

LIBRARIES_MAKEDIR_cridres := $(XTV_PATH)/xtvser/cridres
LIBRARIES_OUTDIR_cridres := $(XTV_PATH)/xtvser/cridres

LIBRARIES_MAKEDIR_xtv_version := $(XTV_PATH)/xtvser/xtv_version/src
LIBRARIES_OUTDIR_xtv_version := $(XTV_PATH)/xtvser/xtv_version

LIBRARIES_MAKEDIR_xclient := $(XTV_PATH)/xtvser/xclient/src
LIBRARIES_OUTDIR_xclient := $(XTV_PATH)/xtvser/xclient

LIBRARIES_MAKEDIR_xdebug$(DT) := $(XTV_PATH)/xtvser/xdebug/src
LIBRARIES_OUTDIR_xdebug$(DT) := $(XTV_PATH)/xtvser/xdebug$(DT)

LIBRARIES_MAKEDIR_mdi := $(XTV_PATH)/xtvser/mdi/src
LIBRARIES_OUTDIR_mdi := $(XTV_PATH)/xtvser/mdi

LIBRARIES_MAKEDIR_xutils := $(XTV_PATH)/xtvser/xutils/src
LIBRARIES_OUTDIR_xutils := $(XTV_PATH)/xtvser/xutils

LIBRARIES_MAKEDIR_xutils_high := $(XTV_PATH)/xtvser/xutils_high/src
LIBRARIES_OUTDIR_xutils_high := $(XTV_PATH)/xtvser/xutils_high

LIBRARIES_MAKEDIR_rhl := $(XTV_PATH)/xtvser/rhl/src
LIBRARIES_OUTDIR_rhl := $(XTV_PATH)/xtvser/rhl

LIBRARIES_MAKEDIR_xpush := $(XTV_PATH)/xtvser/xpush
LIBRARIES_OUTDIR_xpush := $(XTV_PATH)/xtvser/xpush

LIBRARIES_MAKEDIR_rcm := $(XTV_PATH)/xtvser/rcm
LIBRARIES_OUTDIR_rcm := $(XTV_PATH)/xtvser/rcm

LIBRARIES_MAKEDIR_deviceman := $(XTV_PATH)/xtvser/deviceman/src
LIBRARIES_OUTDIR_deviceman := $(XTV_PATH)/xtvser/deviceman


LIBRARIES_MAKEDIR_newbdom := $(XTV_PATH)/xtvser/newbdom
LIBRARIES_OUTDIR_newbdom := $(XTV_PATH)/xtvser/newbdom

LIBRARIES_MAKEDIR_xosglue := $(XTV_PATH)/xtvser/xosglue
LIBRARIES_OUTDIR_xosglue := $(XTV_PATH)/xtvser/xosglue

LIBRARIES_MAKEDIR_series := $(XTV_PATH)/xtvser/series
LIBRARIES_OUTDIR_series := $(XTV_PATH)/xtvser/series

########################
# XINIT
########################
LIBRARIES_MAKEDIR_xinit$(PDL_TYPE)$(XRPC)$(PROXY) := $(XTV_PATH)/xtvser/xinit
LIBRARIES_OUTDIR_xinit$(PDL_TYPE)$(XRPC)$(PROXY) := $(XTV_PATH)/xtvser/xinit$(PDL_TYPE)$(XRPC)$(PROXY)

########################
# XCATALOG
########################
LIBRARIES_MAKEDIR_xcatalog := $(XTV_PATH)/xtvser/xcatalog
LIBRARIES_OUTDIR_xcatalog := $(XTV_PATH)/xtvser/xcatalog

########################
# XPVR
########################
LIBRARIES_MAKEDIR_xpvr := $(XTV_PATH)/xtvser/xpvr
LIBRARIES_OUTDIR_xpvr := $(XTV_PATH)/xtvser/xpvr

########################
# XDAT
########################
LIBRARIES_MAKEDIR_xdat := $(XTV_PATH)/xtvser/xdat/src
LIBRARIES_OUTDIR_xdat := $(XTV_PATH)/xtvser/xdat


########################
# XPSCHED
########################
LIBRARIES_MAKEDIR_xpsched := $(XTV_PATH)/xtvser/xpsched
LIBRARIES_OUTDIR_xpsched := $(XTV_PATH)/xtvser/xpsched

LIBRARIES_MAKEDIR_xdb := $(XTV_PATH)/xtvser/xdb/src
LIBRARIES_OUTDIR_xdb := $(XTV_PATH)/xtvser/xdb

LIBRARIES_MAKEDIR_xsetup := $(XTV_PATH)/xtvser/xsetup/src
LIBRARIES_OUTDIR_xsetup := $(XTV_PATH)/xtvser/xsetup

LIBRARIES_MAKEDIR_rembook := $(XTV_PATH)/xtvser/rembook/src
LIBRARIES_OUTDIR_rembook := $(XTV_PATH)/xtvser/rembook

LIBRARIES_MAKEDIR_cmdhist := $(XTV_PATH)/xtvser/rembook/cmdhist/src
LIBRARIES_OUTDIR_cmdhist := $(XTV_PATH)/xtvser/rembook/cmdhist

########################
# PCDB
########################
LIBRARIES_MAKEDIR_pcdb := $(LIBRARIES_SRCDIR_pcdb)
LIBRARIES_OUTDIR_pcdb := $(LIBRARIES_SRCDIR_pcdb)

########################
# XDIAG
########################
LIBRARIES_MAKEDIR_xdiag := $(XTV_PATH)/xtvser/xdiag/src
LIBRARIES_OUTDIR_xdiag := $(XTV_PATH)/xtvser/xdiag


########################
# SAM
########################
LIBRARIES_MAKEDIR_sam := $(XTV_PATH)/xtvser/sam/src
LIBRARIES_OUTDIR_sam := $(XTV_PATH)/xtvser/sam

########################
# ARA
########################
LIBRARIES_MAKEDIR_ara := $(XTV_PATH)/xtvser/ara
LIBRARIES_OUTDIR_ara := $(XTV_PATH)/xtvser/ara

#################################################################################
#									XTVFS        									#
#################################################################################
LIBRARIES_MAKEDIR_xtvfs := $(XTV_PATH)/xtvser/xtvfs
LIBRARIES_OUTDIR_xtvfs := $(XTV_PATH)/xtvser/xtvfs

LIBRARIES_OUTDIR_linuxportinglayer := $(XTV_PATH)/xtvser/xtvfs/linuxportinglayer
LIBRARIES_MAKEDIR_linuxportinglayer := $(LIBRARIES_OUTDIR_linuxportinglayer)/src

LIBRARIES_MAKEDIR_fs_fos := $(XTV_PATH)/xtvser/fs_fos
LIBRARIES_OUTDIR_fs_fos := $(XTV_PATH)/xtvser/fs_fos


########################
# CTM
########################
LIBRARIES_MAKEDIR_ctm := $(XTV_PATH)/xtvser/ctm
LIBRARIES_OUTDIR_ctm := $(XTV_PATH)/xtvser/ctm

########################
# FT
########################
LIBRARIES_MAKEDIR_ft := $(XTV_PATH)/xtvser/ctm/ft/src
LIBRARIES_OUTDIR_ft := $(XTV_PATH)/xtvser/ft

########################
# PDLSM
########################
LIBRARIES_MAKEDIR_pdlsm := $(XTV_PATH)/xtvser/ctm/pdlsm/PDLSM/src
LIBRARIES_OUTDIR_pdlsm := $(XTV_PATH)/xtvser/pdlsm

########################
# PTH
########################
LIBRARIES_MAKEDIR_pth$(PDL_TYPE) := $(XTV_PATH)/xtvser/pth/Native_Src
LIBRARIES_OUTDIR_pth$(PDL_TYPE) := $(XTV_PATH)/xtvser/pth$(PDL_TYPE)

########################
# IMPEXP
########################
LIBRARIES_MAKEDIR_impexp := $(XTV_PATH)/xtvser/impexp
LIBRARIES_OUTDIR_impexp := $(XTV_PATH)/xtvser/impexp

# CNPMON
########################
LIBRARIES_MAKEDIR_cnpmon := $(XTV_PATH)/xtvser/cnpmon
LIBRARIES_OUTDIR_cnpmon := $(XTV_PATH)/xtvser/cnpmon

########################
# BDLMGR
########################
LIBRARIES_MAKEDIR_bdlmgr := $(XTV_PATH)/xtvser/BDLMGR/src
LIBRARIES_OUTDIR_bdlmgr := $(XTV_PATH)/xtvser/BDLMGR

#########################
#XTAG
#########################
LIBRARIES_MAKEDIR_xtag := $(XTV_PATH)/xtvser/XTAG/src
LIBRARIES_OUTDIR_xtag := $(XTV_PATH)/xtvser/XTAG
########################

########################
# TEST_TOOL
########################

LIBRARIES_MAKEDIR_xrpc_$(TestTools)_$(PROJ_NAME) :=  $(XTV_PATH)/xtvser/test_tools/xrpc
LIBRARIES_OUTDIR_xrpc_$(TestTools)_$(PROJ_NAME) :=  $(XTV_PATH)/xtvser/test_tools/xrpc_$(TestTools)_$(PROJ_NAME)

LIBRARIES_MAKEDIR_xapp_bridge := $(XTV_PATH)/xtvser/test_tools/xapp_bridge/src
LIBRARIES_OUTDIR_xapp_bridge := $(XTV_PATH)/xtvser/test_tools/xapp_bridge

LIBRARIES_MAKEDIR_xremote_msg := $(XTV_PATH)/xtvser/test_tools/xremote_msg/src
LIBRARIES_OUTDIR_xremote_msg := $(XTV_PATH)/xtvser/test_tools/xremote_msg

LIBRARIES_MAKEDIR_xapp_pdb := $(XTV_PATH)/xtvser/test_tools/xapp/engine
LIBRARIES_OUTDIR_xapp_pdb := $(XTV_PATH)/xtvser/test_tools/xapp_pdb

LIBRARIES_MAKEDIR_testpsc:= $(XTV_PATH)/xtvser/test_tools/testpsc/src
LIBRARIES_OUTDIR_testpsc:= $(XTV_PATH)/xtvser/test_tools/testpsc
LIBRARIES_INCDIR_testpsc:= $(XTV_PATH)/xtvser/test_tools/testpsc/inc

LIBRARIES_MAKEDIR_xstubs_middleware := $(XTV_PATH)/xtvser/test_tools/xstubs_middleware/src
LIBRARIES_OUTDIR_xstubs_middleware := $(XTV_PATH)/xtvser/test_tools/xstubs_middleware

LIBRARIES_MAKEDIR_XTV_DROID:= $(XTV_PATH)/xtvser/test_tools/XTV_DROID
LIBRARIES_OUTDIR_XTV_DROID:= $(XTV_PATH)/xtvser/test_tools/XTV_DROID

#################
# Harmonizer G4 #
#################
LIBRARIES_MAKEDIR_xtvharm_g4:=$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/target/src
LIBRARIES_OUTDIR_xtvharm_g4:=$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/target/src
LIBRARIES_INCDIR_xtvharm_g4:=$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/target/inc

LIBRARIES_MAKEDIR_xtvharm_g4_$(HARM_TYPE):=$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/target/src
LIBRARIES_OUTDIR_xtvharm_g4_$(HARM_TYPE):=$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/target

LIBRARIES_MAKEDIR_HFL_DataMgr:=$(XTV_PATH)/xtvser/test_tools/HFL_DataMgr/
LIBRARIES_OUTDIR_HFL_DataMgr:=$(XTV_PATH)/xtvser/test_tools/HFL_DataMgr/

LIBRARIES_MAKEDIR_HFL_DataMgrScriptLoader:=$(XTV_PATH)/xtvser/test_tools/HFL_DataMgrScriptLoader/
LIBRARIES_OUTDIR_HFL_DataMgrScriptLoader:=$(XTV_PATH)/xtvser/test_tools/HFL_DataMgrScriptLoader/

LIBRARIES_MAKEDIR_xtvlite:=$(XTV_PATH)/xtvser/test_tools/xtvlite/src
LIBRARIES_OUTDIR_xtvlite:=$(XTV_PATH)/xtvser/test_tools/xtvlite/src
LIBRARIES_INCDIR_xtvlite:=$(XTV_PATH)/xtvser/test_tools/xtvlite/inc

LIBRARIES_MAKEDIR_xtv_droid:= $(XTV_PATH)/xtvser/test_tools/xtv_droid
LIBRARIES_OUTDIR_xtv_droid:= $(XTV_PATH)/xtvser/test_tools/xtv_droid


########################
# PMON
########################
LIBRARIES_MAKEDIR_pmon := $(XTV_PATH)/xtvser/pmon/src
LIBRARIES_OUTDIR_pmon := $(XTV_PATH)/xtvser/pmon


########################
# LLT
########################
LIBRARIES_MAKEDIR_tools_cunit := ../tools/CUnit-2.0-2
LIBRARIES_OUTDIR_tools_cunit := ../tools/CUnit-2.0-2
LIBRARIES_INCDIR_tools_cunit := ../tools/CUnit-2.0-2


LIBRARIES_MAKEDIR_ms_test_mor := $(XTV_PATH)/xtvser/mediastreamer/test/cunit/
LIBRARIES_OUTDIR_ms_test_mor := $(XTV_PATH)/xtvser/mediastreamer/test/cunit/
LIBRARIES_INCDIR_ms_test_mor := $(XTV_PATH)/xtvser/mediastreamer/test/cunit/

