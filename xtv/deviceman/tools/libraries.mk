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
ifneq (cdi,$(DRIVERS_API))
include $(NDS_ROOT)/platforms/$(NDS_CHIPSET)/platform.mk
endif
include $(NDS_ROOT)/projects/$(NDS_PROJECT)/libraries.mk
include $(NDS_ROOT)/components/$(LIBRARIES_SRCDIR_xtv)/libraries.mk

LIBRARIES_INCDIR_xtvser:=$(LIBRARIES_INCDIR_xtvser)
LIBRARIES_MAKEDIR_xtv:=$(LIBRARIES_MAKEDIR_xtv)
LIBRARIES_OUTDIR_xtv:=$(LIBRARIES_OUTDIR_xtv)
LIBRARIES_INCDIR_xtv:=$(LIBRARIES_INCDIR_xtv)


LIBRARIES_INCDIR_cdi:=cdi/include
LIBRARIES_INCDIR_api_4_0:=api_4_0/inc
LIBRARIES_INCDIR_hdi_4_0:=hdi4/INC
LIBRARIES_INCDIR_interactiveheaders:=interactiveheaders
LIBRARIES_INCDIR_verifier:=verifier/include

ifneq (cdi,$(DRIVERS_API))
LIBRARIES_INCDIR_kernel2:=kernel2/inc
endif


LIBRARIES_MAKEDIR_casm:=casm
LIBRARIES_OUTDIR_casm:=casm
LIBRARIES_INCDIR_casm:=casm/inc

LIBRARIES_MAKEDIR_appengine:=AppEngine
LIBRARIES_OUTDIR_appengine:=AppEngine
LIBRARIES_INCDIR_appengine:=AppEngine/include


LIBRARIES_MAKEDIR_epgengine:=epgengine/Native
LIBRARIES_OUTDIR_epgengine:=epgengine/Native
LIBRARIES_INCDIR_epgengine:=epgengine/Native/code


LIBRARIES_MAKEDIR_cdi_proxy:=cdi_proxy/src
LIBRARIES_OUTDIR_cdi_proxy:=cdi_proxy
LIBRARIES_INCDIR_cdi_proxy:=cdi_proxy/inc

LIBRARIES_MAKEDIR_hdi2cdi_shim:=hdi2cdi_shim/src
LIBRARIES_OUTDIR_hdi2cdi_shim:=hdi2cdi_shim
LIBRARIES_INCDIR_hdi2cdi_shim:=hdi2cdi_shim/inc


LIBRARIES_MAKEDIR_ucos_wrap:=ucos_wrap/src
LIBRARIES_OUTDIR_ucos_wrap:=ucos_wrap
LIBRARIES_INCDIR_ucos_wrap:=ucos_wrap/inc

LIBRARIES_MAKEDIR_appmanager=AppManager
LIBRARIES_OUTDIR_appmanager:=AppManager

LIBRARIES_MAKEDIR_iengine=iEngine
LIBRARIES_OUTDIR_iengine:=iEngine
LIBRARIES_INCDIR_iengine:=iEngine/include

LIBRARIES_MAKEDIR_graphics=Graphics
LIBRARIES_OUTDIR_graphics:=Graphics
LIBRARIES_INCDIR_graphics:=Graphics



LIBRARIES_MAKEDIR_mor_epg:= epg/mor/src
LIBRARIES_OUTDIR_mor_epg:= epg/mor
LIBRARIES_INCDIR_mor_epg:=epg/mor/inc

LIBRARIES_MAKEDIR_conmgr:= conmgr/src
LIBRARIES_OUTDIR_conmgr:= conmgr
LIBRARIES_INCDIR_conmgr:=conmgr/inc

LIBRARIES_MAKEDIR_hotplug:= conmgr/hotplug
LIBRARIES_OUTDIR_hotplug:= hotplug
LIBRARIES_INCDIR_hotplug:=conmgr/inc

LIBRARIES_MAKEDIR_javatestapp=javatestapp/Native
LIBRARIES_OUTDIR_javatestapp:=javatestapp


LIBRARIES_MAKEDIR_ipg_java=$(CUSTOMER_NAME)/Native/code
LIBRARIES_OUTDIR_ipg_java:=$(CUSTOMER_NAME)
LIBRARIES_INCDIR_ipg_java:=$(CUSTOMER_NAME)/Native/


LIBRARIES_MAKEDIR_verifier_glue:= verifier_glue/src
LIBRARIES_OUTDIR_verifier_glue:= verifier_glue


LIBRARIES_MAKEDIR_atol:=../libraries/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_atol:=$(NDS_BUILD_TYPE)

LIBRARIES_MAKEDIR_verifier_stub:=verifier_stub
LIBRARIES_OUTDIR_verifier_stub:=verifier_stub
LIBRARIES_INCDIR_verifier_glue:=verifier_glue/inc




ifeq ($(VOD_TYPE), CABLE_VOD)
ifeq ($(CUSTOMER), GETPVR) 
LIBRARIES_MAKEDIR_verifier:=../libraries/$(KAON_BCM_MIPS4K_LNUX_GET_VOD_01)/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_verifier:=$(NDS_BUILD_TYPE)
endif
ifeq ($(CUSTOMER), AsterPVR)
LIBRARIES_MAKEDIR_verifier:=../libraries/KAON_BCM_MIPS4K_LNUX_ASTER_VOD_01/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_verifier:=$(NDS_BUILD_TYPE)
endif
else
LIBRARIES_MAKEDIR_verifier:=../libraries/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_verifier:=$(NDS_BUILD_TYPE)
endif

LIBRARIES_MAKEDIR_verifier_harm:=../libraries/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_verifier_harm:=$(NDS_BUILD_TYPE)

LIBRARIES_MAKEDIR_vsnprintf:=../libraries/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_vsnprintf:=$(NDS_BUILD_TYPE)

LIBRARIES_MAKEDIR_fabs:=../libraries/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_fabs:=$(NDS_BUILD_TYPE)

LIBRARIES_MAKEDIR_strncat:=../libraries/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_strncat:=$(NDS_BUILD_TYPE)

LIBRARIES_MAKEDIR_strpbrk:=../libraries/$(NDS_PLATFORM)/$(NDS_BUILD_TYPE)
LIBRARIES_OUTDIR_strpbrk:=$(NDS_BUILD_TYPE)

LIBRARIES_MAKEDIR_sunrise:=core/apg/src
LIBRARIES_OUTDIR_sunrise:=core/apg
LIBRARIES_INCDIR_sunrise:=core/sunrise/inc

LIBRARIES_MAKEDIR_AppEngine=AppEngine
LIBRARIES_OUTDIR_AppEngine:=AppEngine/code
LIBRARIES_INCDIR_AppEngine:=AppEngine/include

LIBRARIES_MAKEDIR_epgEngine=epgEngine/Native
LIBRARIES_OUTDIR_epgEngine:=epgEngine/Native
LIBRARIES_INCDIR_epgEngine:=epgEngine/Native/code

LIBRARIES_MAKEDIR_html_engine=HTML_Engine
LIBRARIES_OUTDIR_html_engine:=HTML_Engine
LIBRARIES_INCDIR_html_engine:=HTML_Engine/include

LIBRARIES_MAKEDIR_javascript=JavaScript
LIBRARIES_OUTDIR_javascript:=JavaScript
LIBRARIES_INCDIR_javascript:=JavaScript/include

LIBRARIES_MAKEDIR_network_wrap:=network_wrap
LIBRARIES_OUTDIR_network_wrap:=network_wrap
LIBRARIES_INCDIR_network_wrap:=network_wrap/inc

ifeq ($(VOD_FEATURE_ENABLED), YES)
ifeq ($(DRIVERS_API), cdi)
LIBRARIES_MAKEDIR_rtsp:=RTSP
LIBRARIES_OUTDIR_rtsp:=RTSP
LIBRARIES_INCDIR_rtsp:=RTSP/inc

ifeq ($(VOD_TYPE), IP_VOD)
LIBRARIES_MAKEDIR_mediastreamer:=$(LIBRARIES_SRCDIR_xtvser)/mediastreamer
LIBRARIES_OUTDIR_mediastreamer:=$(LIBRARIES_SRCDIR_xtvser)/mediastreamer
LIBRARIES_INCDIR_mediastreamer:=$(LIBRARIES_SRCDIR_xtvser)/mediastreamer/inc

LIBRARIES_MAKEDIR_xosglue := $(LIBRARIES_SRCDIR_xtvser)/xosglue
LIBRARIES_OUTDIR_xosglue := $(LIBRARIES_SRCDIR_xtvser)/xosglue
endif
endif
endif

##############################################################################
#  The following are pre-compiled libraries
##############################################################################

LIBRARIES_MAKEDIR_j3_dssbax:=core/verifier
LIBRARIES_OUTDIR_j3_dssbax:=core/verifier
LIBRARIES_INCDIR_j3_dssbax:=core/verifier

LIBRARIES_MAKEDIR_j3_dssbax_debug:=core/casm/src
LIBRARIES_OUTDIR_j3_dssbax_debug:=core/casm
LIBRARIES_INCDIR_j3_dssbax_debug:=$(XTV_PATH)/xtvser/inc

LIBRARIES_OUTDIR_j3_dssbax_more_debug:=core/verifier
LIBRARIES_INCDIR_j3_dssbax_more_debug:=core/verifier

LIBRARIES_MAKEDIR_ams_stub:=ams
LIBRARIES_OUTDIR_ams_stub:=ams
LIBRARIES_INCDIR_ams_stub:=ams

LIBRARIES_MAKEDIR_ams:=ams
LIBRARIES_OUTDIR_ams:=ams
LIBRARIES_INCDIR_ams:=ams/inc

LIBRARIES_MAKEDIR_vodstubs:=vod
LIBRARIES_OUTDIR_vodstubs:=vod
LIBRARIES_INCDIR_vodstubs:=vod

LIBRARIES_MAKEDIR_ivgstubs:=vod
LIBRARIES_OUTDIR_ivgstubs:=vod
LIBRARIES_INCDIR_ivgstubs:=vod

LIBRARIES_MAKEDIR_appman:=iengine
LIBRARIES_OUTDIR_appman:=iengine
LIBRARIES_INCDIR_appman:=iengine

LIBRARIES_MAKEDIR_htmleng:=iengine
LIBRARIES_OUTDIR_htmleng:=iengine
LIBRARIES_INCDIR_htmleng:=iengine

LIBRARIES_MAKEDIR_jscript:=iengine
LIBRARIES_OUTDIR_jscript:=iengine
LIBRARIES_INCDIR_jscript:=iengine

LIBRARIES_MAKEDIR_ienglib:=iengine
LIBRARIES_OUTDIR_ienglib:=iengine
LIBRARIES_INCDIR_ienglib:=iengine


########################
# MSP
########################
LIBRARIES_MAKEDIR_msp := msp/msp_core/src
LIBRARIES_OUTDIR_msp := msp
LIBRARIES_INCDIR_msp := msp/msp_core/inc


########################
# COMMON_UTILS
########################
LIBRARIES_MAKEDIR_common_utils := common_utils/src
LIBRARIES_OUTDIR_common_utils := common_utils
LIBRARIES_INCDIR_common_utils := common_utils/inc


########################
# FLM
########################
LIBRARIES_MAKEDIR_flm := flm/src
LIBRARIES_OUTDIR_flm := flm
LIBRARIES_INCDIR_flm := flm/inc

ifneq ($(BOX_TYPE), zapper)
#################
# Labrat        #
#################
LIBRARIES_MAKEDIR_lrt_target_engine := ../../../BUILD_SYSTEM/labrat/src/target/engine
LIBRARIES_OUTDIR_lrt_target_engine := ../../../BUILD_SYSTEM/labrat/target/engine

else
#############################################################
# PSCLite
#############################################################
LIBRARIES_MAKEDIR_psclite:=psclite
LIBRARIES_OUTDIR_psclite:=psclite
LIBRARIES_INCDIR_psclite:=psclite
endif

##############################################################################
#  extra's for debugging
##############################################################################

LIBRARIES_MAKEDIR_nds_apg:=core/nds_apg/src
LIBRARIES_OUTDIR_nds_apg:=core/nds_apg
LIBRARIES_INCDIR_nds_apg:=core/nds_apg

LIBRARIES_MAKEDIR_metadata_stubs:=stubs/metadata_stubs/src
LIBRARIES_OUTDIR_metadata_stubs:=stubs/metadata_stubs
LIBRARIES_INCDIR_metadata_stubs:=stubs/metadata_stubs

LIBRARIES_MAKEDIR_pscdummy:=core/pscdummy/src
LIBRARIES_OUTDIR_pscdummy:=core/pscdummy
LIBRARIES_INCDIR_pscdummy:=core/pscdummy

LIBRARIES_MAKEDIR_CDI:=cdi
LIBRARIES_OUTDIR_CDI:=cdi
LIBRARIES_INCDIR_CDI:=cdi/include

LIBRARIES_MAKEDIR_testxtv:=core/testxtv/src
LIBRARIES_OUTDIR_testxtv:=core/testxtv
LIBRARIES_INCDIR_testxtv:=core/testxtv

LIBRARIES_MAKEDIR_jtst:=core/jtst/src
LIBRARIES_OUTDIR_jtst:=core/jtst
LIBRARIES_INCDIR_jtst:=core/jtst/inc

LIBRARIES_MAKEDIR_dtv_java_ui_r15:=core/dtv_java_ui_r15/src
LIBRARIES_OUTDIR_dtv_java_ui_r15:=core/dtv_java_ui_r15
LIBRARIES_INCDIR_dtv_java_ui_r15:=core/dtv_java_ui_r15/inc

##############################################################################
#  CORE sub libraries
##############################################################################

LIBRARIES_MAKEDIR_core_4_2_apgenq:=core_4_2/apgenq/code
LIBRARIES_OUTDIR_core_4_2_apgenq:=core_4_2/apgenq
LIBRARIES_INCDIR_core_4_2_apgenq:=core_4_2/apgenq/code

LIBRARIES_MAKEDIR_core_4_2_captions:=core_4_2/captions/code
LIBRARIES_OUTDIR_core_4_2_captions:=core_4_2/captions
LIBRARIES_INCDIR_core_4_2_captions:=core_4_2/captions/code

LIBRARIES_MAKEDIR_core_4_2_dbman:=core_4_2/dbman/code
LIBRARIES_OUTDIR_core_4_2_dbman:=core_4_2/dbman
LIBRARIES_INCDIR_core_4_2_dbman:=core_4_2/dbman/code

LIBRARIES_MAKEDIR_core_4_2_dld_fg:=core_4_2/dld_fg/code
LIBRARIES_OUTDIR_core_4_2_dld_fg:=core_4_2/dld_fg
LIBRARIES_INCDIR_core_4_2_dld_fg:=core_4_2/dld_fg/code

LIBRARIES_MAKEDIR_core_4_2_dsmcc:=core_4_2/dsmcc/code
LIBRARIES_OUTDIR_core_4_2_dsmcc:=core_4_2/dsmcc
LIBRARIES_INCDIR_core_4_2_dsmcc:=core_4_2/dsmcc/code

LIBRARIES_MAKEDIR_core_4_2_dvbsi:=core_4_2/dvbsi/code
LIBRARIES_OUTDIR_core_4_2_dvbsi:=core_4_2/dvbsi
LIBRARIES_INCDIR_core_4_2_dvbsi:=core_4_2/dvbsi/code

LIBRARIES_MAKEDIR_core_4_2_file:=core_4_2/file/code
LIBRARIES_OUTDIR_core_4_2_file:=core_4_2/file
LIBRARIES_INCDIR_core_4_2_file:=core_4_2/file/code

LIBRARIES_MAKEDIR_core_4_2_gfx:=core_4_2/gfx/code
LIBRARIES_OUTDIR_core_4_2_gfx:=core_4_2/gfx
LIBRARIES_INCDIR_core_4_2_gfx:=core_4_2/gfx/code

LIBRARIES_MAKEDIR_core_4_2_gui:=core_4_2/gui/code
LIBRARIES_OUTDIR_core_4_2_gui:=core_4_2/gui
LIBRARIES_INCDIR_core_4_2_gui:=core_4_2/gui/code

LIBRARIES_MAKEDIR_core_4_2_httpc:=core_4_2/httpc/code
LIBRARIES_OUTDIR_core_4_2_httpc:=core_4_2/httpc
LIBRARIES_INCDIR_core_4_2_httpc:=core_4_2/httpc/code

LIBRARIES_MAKEDIR_core_4_2_jei:=core_4_2/jei/code
LIBRARIES_OUTDIR_core_4_2_jei:=core_4_2/jei
LIBRARIES_INCDIR_core_4_2_jei:=core_4_2/jei/code

LIBRARIES_MAKEDIR_core_4_2_lowspeed:=core_4_2/lowspeed/code
LIBRARIES_OUTDIR_core_4_2_lowspeed:=core_4_2/lowspeed
LIBRARIES_INCDIR_core_4_2_lowspeed:=core_4_2/lowspeed/code

LIBRARIES_MAKEDIR_core_4_2_memman:=core_4_2/memman/code
LIBRARIES_OUTDIR_core_4_2_memman:=core_4_2/memman
LIBRARIES_INCDIR_core_4_2_memman:=core_4_2/memman/code

LIBRARIES_MAKEDIR_core_4_2_ofs:=core_4_2/ofs/code
LIBRARIES_OUTDIR_core_4_2_ofs:=core_4_2/ofs
LIBRARIES_INCDIR_core_4_2_ofs:=core_4_2/ofs/code

LIBRARIES_MAKEDIR_core_4_2_scrnman:=core_4_2/scrnman/code
LIBRARIES_OUTDIR_core_4_2_scrnman:=core_4_2/scrnman
LIBRARIES_INCDIR_core_4_2_scrnman:=core_4_2/scrnman/code

LIBRARIES_MAKEDIR_core_4_2_servmon:=core_4_2/servmon/code
LIBRARIES_OUTDIR_core_4_2_servmon:=core_4_2/servmon
LIBRARIES_INCDIR_core_4_2_servmon:=core_4_2/servmon/code

LIBRARIES_MAKEDIR_core_4_2_system:=core_4_2/system/code
LIBRARIES_OUTDIR_core_4_2_system:=core_4_2/system
LIBRARIES_INCDIR_core_4_2_system:=core_4_2/system/code

LIBRARIES_MAKEDIR_core_4_2_treck:=core_4_2/treck/code
LIBRARIES_OUTDIR_core_4_2_treck:=core_4_2/treck
LIBRARIES_INCDIR_core_4_2_treck:=core_4_2/treck/code

LIBRARIES_MAKEDIR_core_4_2_xtvsupt:=core_4_2/xtvsupt/code
LIBRARIES_OUTDIR_core_4_2_xtvsupt:=core_4_2/xtvsupt
LIBRARIES_INCDIR_core_4_2_xtvsupt:=core_4_2/xtvsupt/code

############################################################################
# CORE 4.0 sub libraries
############################################################################

LIBRARIES_MAKEDIR_core_4_0_apgenq:=$(LIBRARIES_SRCDIR_core_4_0)/apgenq/code
LIBRARIES_OUTDIR_core_4_0_apgenq:=$(LIBRARIES_SRCDIR_core_4_0)/apgenq
LIBRARIES_INCDIR_core_4_0_apgenq:=$(LIBRARIES_SRCDIR_core_4_0)/apgenq/code

LIBRARIES_MAKEDIR_core_4_0_captions:=$(LIBRARIES_SRCDIR_core_4_0)/captions/code
LIBRARIES_OUTDIR_core_4_0_captions:=$(LIBRARIES_SRCDIR_core_4_0)/captions
LIBRARIES_INCDIR_core_4_0_captions:=$(LIBRARIES_SRCDIR_core_4_0)/captions/code

LIBRARIES_MAKEDIR_core_4_0_dbman:=$(LIBRARIES_SRCDIR_core_4_0)/dbman/code
LIBRARIES_OUTDIR_core_4_0_dbman:=$(LIBRARIES_SRCDIR_core_4_0)/dbman
LIBRARIES_INCDIR_core_4_0_dbman:=$(LIBRARIES_SRCDIR_core_4_0)/dbman/code

LIBRARIES_MAKEDIR_core_4_0_dld_fg:=$(LIBRARIES_SRCDIR_core_4_0)/dld_fg/code
LIBRARIES_OUTDIR_core_4_0_dld_fg:=$(LIBRARIES_SRCDIR_core_4_0)/dld_fg
LIBRARIES_INCDIR_core_4_0_dld_fg:=$(LIBRARIES_SRCDIR_core_4_0)/dld_fg/code

LIBRARIES_MAKEDIR_core_4_0_dsmcc:=$(LIBRARIES_SRCDIR_core_4_0)/dsmcc/code
LIBRARIES_OUTDIR_core_4_0_dsmcc:=$(LIBRARIES_SRCDIR_core_4_0)/dsmcc
LIBRARIES_INCDIR_core_4_0_dsmcc:=$(LIBRARIES_SRCDIR_core_4_0)/dsmcc/code

LIBRARIES_MAKEDIR_core_4_0_dvbsi:=$(LIBRARIES_SRCDIR_core_4_0)/dvbsi/code
LIBRARIES_OUTDIR_core_4_0_dvbsi:=$(LIBRARIES_SRCDIR_core_4_0)/dvbsi
LIBRARIES_INCDIR_core_4_0_dvbsi:=$(LIBRARIES_SRCDIR_core_4_0)/dvbsi/code

LIBRARIES_MAKEDIR_core_4_0_file:=$(LIBRARIES_SRCDIR_core_4_0)/file/code
LIBRARIES_OUTDIR_core_4_0_file:=$(LIBRARIES_SRCDIR_core_4_0)/file
LIBRARIES_INCDIR_core_4_0_file:=$(LIBRARIES_SRCDIR_core_4_0)/file/code

LIBRARIES_MAKEDIR_core_4_0_gfx:=$(LIBRARIES_SRCDIR_core_4_0)/gfx/code
LIBRARIES_OUTDIR_core_4_0_gfx:=$(LIBRARIES_SRCDIR_core_4_0)/gfx
LIBRARIES_INCDIR_core_4_0_gfx:=$(LIBRARIES_SRCDIR_core_4_0)/gfx/code

LIBRARIES_MAKEDIR_core_4_0_gui:=$(LIBRARIES_SRCDIR_core_4_0)/gui/code
LIBRARIES_OUTDIR_core_4_0_gui:=$(LIBRARIES_SRCDIR_core_4_0)/gui
LIBRARIES_INCDIR_core_4_0_gui:=$(LIBRARIES_SRCDIR_core_4_0)/gui/code

LIBRARIES_MAKEDIR_core_4_0_httpc:=$(LIBRARIES_SRCDIR_core_4_0)/httpc/code
LIBRARIES_OUTDIR_core_4_0_httpc:=$(LIBRARIES_SRCDIR_core_4_0)/httpc
LIBRARIES_INCDIR_core_4_0_httpc:=$(LIBRARIES_SRCDIR_core_4_0)/httpc/code

LIBRARIES_MAKEDIR_core_4_0_jei:=$(LIBRARIES_SRCDIR_core_4_0)/jei/code
LIBRARIES_OUTDIR_core_4_0_jei:=$(LIBRARIES_SRCDIR_core_4_0)/jei
LIBRARIES_INCDIR_core_4_0_jei:=$(LIBRARIES_SRCDIR_core_4_0)/jei/code

LIBRARIES_MAKEDIR_core_4_0_lowspeed:=$(LIBRARIES_SRCDIR_core_4_0)/lowspeed/code
LIBRARIES_OUTDIR_core_4_0_lowspeed:=$(LIBRARIES_SRCDIR_core_4_0)/lowspeed
LIBRARIES_INCDIR_core_4_0_lowspeed:=$(LIBRARIES_SRCDIR_core_4_0)/lowspeed/code

LIBRARIES_MAKEDIR_core_4_0_memman:=$(LIBRARIES_SRCDIR_core_4_0)/memman/code
LIBRARIES_OUTDIR_core_4_0_memman:=$(LIBRARIES_SRCDIR_core_4_0)/memman
LIBRARIES_INCDIR_core_4_0_memman:=$(LIBRARIES_SRCDIR_core_4_0)/memman/code

LIBRARIES_MAKEDIR_core_4_0_ofs:=$(LIBRARIES_SRCDIR_core_4_0)/ofs/code
LIBRARIES_OUTDIR_core_4_0_ofs:=$(LIBRARIES_SRCDIR_core_4_0)/ofs
LIBRARIES_INCDIR_core_4_0_ofs:=$(LIBRARIES_SRCDIR_core_4_0)/ofs/code

LIBRARIES_MAKEDIR_core_4_0_scrnman:=$(LIBRARIES_SRCDIR_core_4_0)/scrnman/code
LIBRARIES_OUTDIR_core_4_0_scrnman:=$(LIBRARIES_SRCDIR_core_4_0)/scrnman
LIBRARIES_INCDIR_core_4_0_scrnman:=$(LIBRARIES_SRCDIR_core_4_0)/scrnman/code

LIBRARIES_MAKEDIR_core_4_0_servmon:=$(LIBRARIES_SRCDIR_core_4_0)/servmon/code
LIBRARIES_OUTDIR_core_4_0_servmon:=$(LIBRARIES_SRCDIR_core_4_0)/servmon
LIBRARIES_INCDIR_core_4_0_servmon:=$(LIBRARIES_SRCDIR_core_4_0)/servmon/code

LIBRARIES_MAKEDIR_core_4_0_system:=$(LIBRARIES_SRCDIR_core_4_0)/system/code
LIBRARIES_OUTDIR_core_4_0_system:=$(LIBRARIES_SRCDIR_core_4_0)/system
LIBRARIES_INCDIR_core_4_0_system:=$(LIBRARIES_SRCDIR_core_4_0)/system/code

LIBRARIES_MAKEDIR_core_4_0_treck:=$(LIBRARIES_SRCDIR_core_4_0)/treck/code
LIBRARIES_OUTDIR_core_4_0_treck:=$(LIBRARIES_SRCDIR_core_4_0)/treck
LIBRARIES_INCDIR_core_4_0_treck:=$(LIBRARIES_SRCDIR_core_4_0)/treck/code

LIBRARIES_MAKEDIR_core_4_0_xtvsupt:=$(LIBRARIES_SRCDIR_core_4_0)/xtvsupt/code
LIBRARIES_OUTDIR_core_4_0_xtvsupt:=$(LIBRARIES_SRCDIR_core_4_0)/xtvsupt
LIBRARIES_INCDIR_core_4_0_xtvsupt:=$(LIBRARIES_SRCDIR_core_4_0)/xtvsupt/code

LIBRARIES_MAKEDIR_core_4_0_cdb:=$(LIBRARIES_SRCDIR_core_4_0)/cdb/code
LIBRARIES_OUTDIR_core_4_0_cdb:=$(LIBRARIES_SRCDIR_core_4_0)/cdb
LIBRARIES_INCDIR_core_4_0_cdb:=$(LIBRARIES_SRCDIR_core_4_0)/cdb/code


########################
# CUNIT TOOL
########################
LIBRARIES_MAKEDIR_tools_cunit := tools/CUnit-2.0-2
LIBRARIES_OUTDIR_tools_cunit := tools/CUnit-2.0-2
LIBRARIES_INCDIR_tools_cunit:=tools/CUnit-2.0-2

