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
#  Author       :  Yanor Barros
#  Type of file :  makefile
#  Description  :  This file has the project specific library's. Either to build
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

LIBRARIES_MAKEDIR_verifier_glue:= verifier_glue/src
LIBRARIES_OUTDIR_verifier_glue:= verifier_glue

LIBRARIES_MAKEDIR_atol:=../libraries/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_atol:=$(NDS_BUILD_TYPE)

LIBRARIES_MAKEDIR_verifier_stub:=verifier_stub
LIBRARIES_OUTDIR_verifier_stub:=verifier_stub

LIBRARIES_MAKEDIR_verifier:=../libraries/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_verifier:=$(NDS_BUILD_TYPE)

LIBRARIES_MAKEDIR_verifier_harm:=../libraries/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_verifier_harm:=$(NDS_BUILD_TYPE)


##############################################################################
#  The following are pre-compiled libraries
##############################################################################

LIBRARIES_MAKEDIR_cdi_proxy:=evo_middleware/HAL/cdi_proxy/src
LIBRARIES_OUTDIR_cdi_proxy:=evo_middleware/HAL/cdi_proxy
LIBRARIES_INCDIR_cdi_proxy:=evo_middleware/HAL/cdi_proxy/inc

LIBRARIES_MAKEDIR_hdi2cdi_shim:=hdi2cdi_shim/src
LIBRARIES_OUTDIR_hdi2cdi_shim:=hdi2cdi_shim
LIBRARIES_INCDIR_hdi2cdi_shim:=hdi2cdi_shim/inc

LIBRARIES_MAKEDIR_ucos_wrap:=evo_middleware/HAL/ucos_wrap/src
LIBRARIES_OUTDIR_ucos_wrap:=evo_middleware/HAL/ucos_wrap
LIBRARIES_INCDIR_ucos_wrap:=evo_middleware/HAL/ucos_wrap/inc

LIBRARIES_MAKEDIR_j3_dssbax:=core/verifier
LIBRARIES_OUTDIR_j3_dssbax:=core/verifier
LIBRARIES_INCDIR_j3_dssbax:=core/verifier

LIBRARIES_MAKEDIR_j3_dssbax_debug:=core/casm/src
LIBRARIES_OUTDIR_j3_dssbax_debug:=core/casm
LIBRARIES_INCDIR_j3_dssbax_debug:=$(XTV_PATH)/xtvser/inc

LIBRARIES_OUTDIR_j3_dssbax_more_debug:=core/verifier
LIBRARIES_INCDIR_j3_dssbax_more_debug:=core/verifier

LIBRARIES_MAKEDIR_vodstubs:=vod
LIBRARIES_OUTDIR_vodstubs:=vod
LIBRARIES_INCDIR_vodstubs:=vod

LIBRARIES_MAKEDIR_ivgstubs:=vod
LIBRARIES_OUTDIR_ivgstubs:=vod
LIBRARIES_INCDIR_ivgstubs:=vod

####################################################################################
#              XTV COMPONENTS                                                      #
####################################################################################
LIBRARIES_MAKEDIR_mediastreamer:=$(XTV_PATH)/xtvser/mediastreamer
LIBRARIES_OUTDIR_mediastreamer:=$(XTV_PATH)/xtvser/mediastreamer
LIBRARIES_INCDIR_mediastreamer:=$(XTV_PATH)/xtvser/mediastreamer/inc

LIBRARIES_MAKEDIR_CDL:=$(XTV_PATH)/xtvser/cdl
LIBRARIES_OUTDIR_CDL:=$(XTV_PATH)/xtvser/cdl
LIBRARIES_INCDIR_CDL:=$(XTV_PATH)/xtvser/cdl/inc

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

LIBRARIES_MAKEDIR_xdebug := $(XTV_PATH)/xtvser/xdebug/src
LIBRARIES_OUTDIR_xdebug := $(XTV_PATH)/xtvser/xdebug

LIBRARIES_MAKEDIR_xdebug_d2d := $(XTV_PATH)/xtvser/xdebug/src
LIBRARIES_OUTDIR_xdebug_d2d := $(XTV_PATH)/xtvser/xdebug_d2d

LIBRARIES_MAKEDIR_xdebug_d2s := $(XTV_PATH)/xtvser/xdebug/src
LIBRARIES_OUTDIR_xdebug_d2s := $(XTV_PATH)/xtvser/xdebug_d2s

LIBRARIES_MAKEDIR_mdi := $(XTV_PATH)/xtvser/mdi/src
LIBRARIES_OUTDIR_mdi := $(XTV_PATH)/xtvser/mdi

LIBRARIES_MAKEDIR_xutils := $(XTV_PATH)/xtvser/xutils/src
LIBRARIES_OUTDIR_xutils := $(XTV_PATH)/xtvser/xutils

LIBRARIES_MAKEDIR_rhl := $(XTV_PATH)/xtvser/rhl/src
LIBRARIES_OUTDIR_rhl := $(XTV_PATH)/xtvser/rhl

LIBRARIES_MAKEDIR_xosglue := $(XTV_PATH)/xtvser/xosglue
LIBRARIES_OUTDIR_xosglue := $(XTV_PATH)/xtvser/xosglue

LIBRARIES_MAKEDIR_xosglue_posix := $(XTV_PATH)/xtvser/xosglue/posix/src
LIBRARIES_OUTDIR_xosglue_posix := $(XTV_PATH)/xtvser/xosglue/posix

LIBRARIES_MAKEDIR_xosglue_os20 := $(XTV_PATH)/xtvser/xosglue/os20/src
LIBRARIES_OUTDIR_xosglue_os20 := $(XTV_PATH)/xtvser/xosglue/os20

LIBRARIES_MAKEDIR_xosglue_xucos := $(XTV_PATH)/xtvser/xosglue/xucos/src
LIBRARIES_OUTDIR_xosglue_xucos := $(XTV_PATH)/xtvser/xosglue/xucos

LIBRARIES_MAKEDIR_xosglue_nucleus := $(XTV_PATH)/xtvser/xosglue/nucleus/src
LIBRARIES_OUTDIR_xosglue_nucleus := $(XTV_PATH)/xtvser/xosglue/nucleus

LIBRARIES_MAKEDIR_xtv_version := $(XTV_PATH)/xtvser/xtv_version/src
LIBRARIES_OUTDIR_xtv_version := $(XTV_PATH)/xtvser/xtv_version

#################
# Harmonizer G4 #
#################
LIBRARIES_MAKEDIR_xtvharm_g4:=$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/target/src
LIBRARIES_OUTDIR_xtvharm_g4:=$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/target/src
LIBRARIES_INCDIR_xtvharm_g4:=$(XTV_PATH)/xtvser/test_tools/xtvharm_g4/target/inc

LIBRARIES_MAKEDIR_xtvlite:=$(XTV_PATH)/xtvser/test_tools/xtvlite/src
LIBRARIES_OUTDIR_xtvlite:=$(XTV_PATH)/xtvser/test_tools/xtvlite/src
LIBRARIES_INCDIR_xtvlite:=$(XTV_PATH)/xtvser/test_tools/xtvlite/inc

#####################################################################################
#                XTVFS     						            #
#####################################################################################
LIBRARIES_MAKEDIR_xtvfs := $(XTV_PATH)/xtvser/xtvfs
LIBRARIES_OUTDIR_xtvfs := $(XTV_PATH)/xtvser/xtvfs

LIBRARIES_MAKEDIR_fs_fos := $(XTV_PATH)/xtvser/fs_fos
LIBRARIES_OUTDIR_fs_fos := $(XTV_PATH)/xtvser/fs_fos

LIBRARIES_MAKEDIR_$(FACADE) := $(XTV_PATH)/xtvser/xtvfs/$(FACADE)/src
LIBRARIES_OUTDIR_$(FACADE) := $(XTV_PATH)/xtvser/xtvfs/$(FACADE)

LIBRARIES_MAKEDIR_xtvfsmdmfacade := $(XTV_PATH)/xtvser/xtvfs/xtvfsmdmfacade
LIBRARIES_OUTDIR_xtvfsmdmfacade := $(XTV_PATH)/xtvser/xtvfs/xtvfsmdmfacade

LIBRARIES_MAKEDIR_$(MDM_FACADE) := $(XTV_PATH)/xtvser/xtvfs/xtvfsmdmfacade/$(MDM_FACADE)/src
LIBRARIES_OUTDIR_$(MDM_FACADE) := $(XTV_PATH)/xtvser/xtvfs/xtvfsmdmfacade/$(MDM_FACADE)

LIBRARIES_MAKEDIR_mpeg_standard := $(XTV_PATH)/xtvser/xtvfs/mpeg_standard
LIBRARIES_OUTDIR_mpeg_standard := $(XTV_PATH)/xtvser/xtvfs/mpeg_standard

LIBRARIES_MAKEDIR_$(MPEG_STANDARD) := $(XTV_PATH)/xtvser/xtvfs/mpeg_standard/$(MPEG_STANDARD)/src
LIBRARIES_OUTDIR_$(MPEG_STANDARD) := $(XTV_PATH)/xtvser/xtvfs/mpeg_standard/$(MPEG_STANDARD)

LIBRARIES_MAKEDIR_ertfs := $(XTV_PATH)/xtvser/xtvfs/ertfs/src
LIBRARIES_OUTDIR_ertfs := $(XTV_PATH)/xtvser/xtvfs/ertfs

LIBRARIES_MAKEDIR_extmanager := $(XTV_PATH)/xtvser/xtvfs/extmanager/src
LIBRARIES_OUTDIR_extmanager := $(XTV_PATH)/xtvser/xtvfs/extmanager

LIBRARIES_MAKEDIR_fat := $(XTV_PATH)/xtvser/xtvfs/fat/src
LIBRARIES_OUTDIR_fat := $(XTV_PATH)/xtvser/xtvfs/fat

LIBRARIES_MAKEDIR_freespace := $(XTV_PATH)/xtvser/xtvfs/freespace/src
LIBRARIES_OUTDIR_freespace := $(XTV_PATH)/xtvser/xtvfs/freespace

LIBRARIES_MAKEDIR_infrastructure := $(XTV_PATH)/xtvser/xtvfs/infrastructure/src
LIBRARIES_OUTDIR_infrastructure := $(XTV_PATH)/xtvser/xtvfs/infrastructure

LIBRARIES_MAKEDIR_powermngr := $(XTV_PATH)/xtvser/xtvfs/powermngr/src
LIBRARIES_OUTDIR_powermngr := $(XTV_PATH)/xtvser/xtvfs/powermngr

LIBRARIES_MAKEDIR_powermngrstub := $(XTV_PATH)/xtvser/xtvfs/powermngrstub/src
LIBRARIES_OUTDIR_powermngrstub := $(XTV_PATH)/xtvser/xtvfs/powermngrstub

LIBRARIES_MAKEDIR_xtvfs_api := $(XTV_PATH)/xtvser/xtvfs/xtvfs_api/src
LIBRARIES_OUTDIR_xtvfs_api := $(XTV_PATH)/xtvser/xtvfs/xtvfs_api

LIBRARIES_MAKEDIR_xtvfs_low := $(XTV_PATH)/xtvser/xtvfs/xtvfs_low/src
LIBRARIES_OUTDIR_xtvfs_low := $(XTV_PATH)/xtvser/xtvfs/xtvfs_low

LIBRARIES_MAKEDIR_xtvfs_task := $(XTV_PATH)/xtvser/xtvfs/xtvfs_task/src
LIBRARIES_OUTDIR_xtvfs_task := $(XTV_PATH)/xtvser/xtvfs/xtvfs_task

LIBRARIES_OUTDIR_xtvfs_format := $(XTV_PATH)/xtvser/xtvfs/XtvfsFormat
LIBRARIES_MAKEDIR_xtvfs_format := $(LIBRARIES_OUTDIR_xtvfs_format)/src

LIBRARIES_OUTDIR_xtvfs_dir := $(XTV_PATH)/xtvser/xtvfs/dir
LIBRARIES_MAKEDIR_xtvfs_dir := $(LIBRARIES_OUTDIR_xtvfs_dir)/src

LIBRARIES_OUTDIR_linuxportinglayer := $(XTV_PATH)/xtvser/xtvfs/linuxportinglayer
LIBRARIES_MAKEDIR_linuxportinglayer := $(LIBRARIES_OUTDIR_linuxportinglayer)/src

LIBRARIES_MAKEDIR_platform := $(XTV_PATH)/xtvser/xtvfs/platform
LIBRARIES_OUTDIR_platform := $(XTV_PATH)/xtvser/xtvfs/platform

LIBRARIES_MAKEDIR_$(PLATFORM) := $(XTV_PATH)/xtvser/xtvfs/platform/$(PLATFORM)/src
LIBRARIES_OUTDIR_$(PLATFORM) := $(XTV_PATH)/xtvser/xtvfs/platform/$(PLATFORM)

LIBRARIES_MAKEDIR_xtvma_api := $(XTV_PATH)/xtvser/xtvfs/xtvma_api/src
LIBRARIES_OUTDIR_xtvma_api := $(XTV_PATH)/xtvser/xtvfs/xtvma_api


#############################################################
# PSCLite
#############################################################


##############################################################################
#  extra's for debugging 
##############################################################################

