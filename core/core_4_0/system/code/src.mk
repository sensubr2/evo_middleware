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
#  File Name    :  src.mk
#  Version      :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling smp
#
##############################################################################
#
#  Modification History
#  --------------------
#
# Preliminary version
#
##############################################################################
#
#  Symbols appearing in this script
#  --------------------------------
#  Name                 Description
#  ----                 -----------
#  COMPONENT_C_FILES    Exported list of ".c" files to be compiled.
#
#  Symbols imported into this script
#  ---------------------------------
#  Name                                 Description
#  ----                                 -----------
#  SOURCE_OFFSET                        Offset from the source location
#
##############################################################################

ifeq ($(APP), harmg4)
COMPONENT_C_FILES:=sempool.c
COMPONENT_C_FILES+=rtc.c
COMPONENT_C_FILES+=coremain.c
COMPONENT_C_FILES+=strlib.c
COMPONENT_C_FILES+=mem_obj.c
COMPONENT_C_FILES+=apirtc.c
COMPONENT_C_FILES+=keyhandling.c

else

ifeq ($(APP), ffextract)
COMPONENT_C_FILES:=apirtc.c
COMPONENT_C_FILES+=sempool.c
COMPONENT_C_FILES+=rtc.c
COMPONENT_C_FILES+=coremain.c
COMPONENT_C_FILES+=strlib.c
COMPONENT_C_FILES+=mem_obj.c

else
COMPONENT_C_FILES:=apirtc.c
COMPONENT_C_FILES+=strlib.c
COMPONENT_C_FILES+=apiusrio.c
COMPONENT_C_FILES+=apierror.c
COMPONENT_C_FILES+=core_cfg.c
COMPONENT_C_FILES+=corehdi.c
COMPONENT_C_FILES+=coreid.c
COMPONENT_C_FILES+=corejump.c
COMPONENT_C_FILES+=coremain.c
COMPONENT_C_FILES+=coreprintf.c
COMPONENT_C_FILES+=engine.c
COMPONENT_C_FILES+=in_modem.c
COMPONENT_C_FILES+=initcore.c
COMPONENT_C_FILES+=modem.c
COMPONENT_C_FILES+=rtc.c
ifeq ($(findstring OQTP_SGW_USED,$(COMPONENT_CC_DEFINES)),OQTP_SGW_USED)
COMPONENT_C_FILES+=sgwudp.c
endif
COMPONENT_C_FILES+=task254.c
COMPONENT_C_FILES+=md5.c
COMPONENT_C_FILES+=sysutils.c
COMPONENT_C_FILES+=apisystem.c
COMPONENT_C_FILES+=execreq.c
ifeq ($(findstring CORE_CONFIG_HTTP_HEARTBEAT,$(COMPONENT_CC_DEFINES)),CORE_CONFIG_HTTP_HEARTBEAT)
COMPONENT_C_FILES+=httpreq.c
COMPONENT_C_FILES+=hwei_bo.c
endif
COMPONENT_C_FILES+=sw_wdt.c
COMPONENT_C_FILES+=sempool.c
COMPONENT_C_FILES+=api_upnp.c
COMPONENT_C_FILES+=osdlang.c
COMPONENT_C_FILES+=nvhdiwrp.c
ifneq ($(CDI),used)
COMPONENT_C_FILES+=hdi_adapt.c
endif
COMPONENT_C_FILES+=cdi_adapt.c
COMPONENT_C_FILES+=keyhandling.c
COMPONENT_C_FILES+=apievent.c
COMPONENT_C_FILES+=corehashutil.c
COMPONENT_C_FILES+=abrdiagnostics.c
ifeq ($(FEATURE_CONTIGMEM_AND_RAM_MEM_ANALYSIS),used)
COMPONENT_C_FILES+=memorycalculation.c
endif

ifeq ($(FEATURE_UPNP_REMOTE_UI_SERVICE),used)
COMPONENT_C_FILES+=upnp_mgr.c
endif

ifeq ($(FEATURE_VWS_SUPPORT),used)
ifneq ($(FEATURE_VWSD_NOT_SUPPORTED),used)
COMPONENT_C_FILES+=upnp_mgr.c
endif
endif

ifeq ($(FEATURE_UPNP_MEDIASERVER),used)
COMPONENT_C_FILES+=upnp_mgr.c
COMPONENT_C_FILES+=descutils.c
COMPONENT_C_FILES+=ums_dm_mw_if.c
endif

ifeq ($(FEATURE_UPNP_MEDIARENDERER),used)
COMPONENT_C_FILES+=upnp_mgr.c
COMPONENT_C_FILES+=descutils.c
endif

ifeq ($(FEATURE_MEDIA_EXTENDER), used)
COMPONENT_C_FILES+=upnp_mgr.c
endif

ifeq ($(FEATURE_MR_DVR_CLIENT),used)
COMPONENT_C_FILES+=upnp_mgr.c
endif


ifeq ($(FEATURE_MR_DVR_CLIENT_PH2),used)
COMPONENT_C_FILES+=upnp_mgr.c
endif

ifeq ($(FEATURE_DIAL_SERVER),used)
COMPONENT_C_FILES+=upnp_mgr.c
endif

ifeq ($(FEATURE_CALLER_ID_SUPPORT),used)
COMPONENT_C_FILES+=callerid.c
endif

ifeq ($(CORE_XDEBUG_PATH),IP)
COMPONENT_C_FILES+=netdiags.c
else
ifeq ($(FEATURE_IP_CALLBACK), used)
COMPONENT_C_FILES+=netdiags.c
else
ifeq ($(FEATURE_IPTV), used)
COMPONENT_C_FILES+=netdiags.c
else
ifeq ($(FEATURE_IP_PDL), used)
COMPONENT_C_FILES+=netdiags.c
else
ifeq ($(FEATURE_IP_VOD), used)
COMPONENT_C_FILES+=netdiags.c
COMPONENT_C_FILES+=nds_os.c
else
ifeq ($(FEATURE_CABLE_VOD), used)
COMPONENT_C_FILES+=netdiags.c
else
ifeq ($(FEATURE_IP_SUPPORT), used)
COMPONENT_C_FILES+=netdiags.c
endif
endif
endif
endif
endif
endif
endif


ifeq ($(FEATURE_IP_PDL), used)
COMPONENT_C_FILES+=hostconf.c
endif

ifeq ($(PROFILER), used)
COMPONENT_C_FILES+=prfagent.c
endif

ifeq ($(FEATURE_CORE_EXTENDED_NVRAM_SUPPORT), used)
COMPONENT_C_FILES+=core_env.c
else
COMPONENT_C_FILES+=core_nv.c
endif

COMPONENT_C_FILES+=mem_obj.c

ifeq ($(FEATURE_MULTI_PROC_SYSTEM), used)
COMPONENT_C_FILES+=mws.c
COMPONENT_C_FILES+=mwc.c
endif

endif
endif

ifeq ($(FEATURE_CONTENT_STREAMING), used)
COMPONENT_C_FILES+=psi_gen.c
COMPONENT_C_FILES+=crc.c
else
ifeq ($(FEATURE_SYNC_AND_GO), used)
COMPONENT_C_FILES+=psi_gen.c
COMPONENT_C_FILES+=crc.c
endif
endif

ifeq ($(FEATURE_MEDIA_GATEWAY),used)
COMPONENT_C_FILES+=psi_gen.c
COMPONENT_C_FILES+=crc.c
endif

ifeq ($(FEATURE_IP_MULTI_PROCESS_ENV_SUPPORT),used)
COMPONENT_C_FILES+=ip_init.c
endif

ifeq ($(FEATURE_ANDROID_SUPPORT), used)
COMPONENT_C_FILES+=mw_jniinit.cpp
COMPONENT_C_FILES+=subt_jniinit.cpp
endif

ifeq ($(DBUS),on)
COMPONENT_C_FILES+=dbus_utils.c
endif

###################
# End of Makefile #
###################
