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
##############################################################################

LOCAL_MSG:= "************ In AppEngine RPC files *************"
    $(call WARNING, LOCAL_MSG)

COMPONENT_C_FILES+=appengrpc/appengrpc.c

ifeq (MW_PROCESS, $(strip $(EVOLUTION_PROCESS_TYPE)))
COMPONENT_C_FILES+=appengrpc/server/appbaseserver.c
COMPONENT_C_FILES+=appengrpc/server/appengrpcserver.c
ifeq ($(strip $(FEATURE_CMAF_2_0)), used)
ifeq ($(strip $(FEATURE_AUTO_STANDBY)), used)
COMPONENT_C_FILES+=appengrpc/server/autostandbyserver.c
endif /* FEATURE_AUTO_STANDBY */
endif /* FEATURE_CMAF_2_0 */
COMPONENT_C_FILES+=appengrpc/server/pmmserver.c
COMPONENT_C_FILES+=appengrpc/server/dvbeimserver.c
COMPONENT_C_FILES+=appengrpc/server/dvbsimserver.c
COMPONENT_C_FILES+=appengrpc/server/hidefserver.c
COMPONENT_C_FILES+=appengrpc/server/networksearchserver.c
COMPONENT_C_FILES+=appengrpc/server/serverlistener.c
COMPONENT_C_FILES+=appengrpc/server/storageserver.c
COMPONENT_C_FILES+=appengrpc/server/streamstateserver.c
COMPONENT_C_FILES+=appengrpc/server/systemserver.c
COMPONENT_C_FILES+=appengrpc/server/transportstreamserver.c
COMPONENT_C_FILES+=appengrpc/server/videoguardserver.c
COMPONENT_C_FILES+=appengrpc/server/diagnosticsserver.c
COMPONENT_C_FILES+=appengrpc/server/contextserver.c
COMPONENT_C_FILES+=appengrpc/server/onsimserver.c
COMPONENT_C_FILES+=appengrpc/server/ofsserver.c
COMPONENT_C_FILES+=appengrpc/server/streamserver.c

ifeq ($(strip $(FEATURE_WIFI_USB_CLIENT_SUPPORT)), used)
COMPONENT_C_FILES+=appengrpc/server/wifiserver.c
endif

ifeq ($(strip $(FEATURE_WIFI_CLIENT_SUPPORT)), used)
COMPONENT_C_FILES+=appengrpc/server/wifiserver.c
endif

ifeq ($(FEATURE_NETFLIX_APP), used) 
COMPONENT_C_FILES+=appengrpc/server/netflix_vgcdrmserver.c
endif
ifeq ($(strip $(FEATURE_CHINESE_INPUT_METHOD)), used)
COMPONENT_C_FILES+=appengrpc/server/pinyinserver.c
endif

ifeq (used, $(strip $(ENGINE_ENABLE_MEDIAPLAYER_SUPPORT)))
COMPONENT_C_FILES+=appengrpc/server/mediaplayerserver.c
endif

ifeq (used, $(strip $(FEATURE_PRE_INTEGRATED_OTT_APPS)))
COMPONENT_C_FILES+=appengrpc/server/preintottappserver.c
endif

ifeq (used, $(strip $(FEATURE_EPG_ADS)))
COMPONENT_C_FILES+=appengrpc/server/epgadsserver.c
endif

COMPONENT_C_FILES+=appengrpc/server/appvodserver.c
COMPONENT_C_FILES+=appengrpc/server/ipserver.c
COMPONENT_C_FILES+=appengrpc/server/frontpanelserver.c
COMPONENT_C_FILES+=appengrpc/server/xtveimserver.c
COMPONENT_C_FILES+=appengrpc/server/xtvsimserver.c
COMPONENT_C_FILES+=appengrpc/server/xtvrcmserver.c
COMPONENT_C_FILES+=appengrpc/server/bmailserver.c
COMPONENT_C_FILES+=appengrpc/server/pinmanserver.c
COMPONENT_C_FILES+=appengrpc/server/playerserver.c
COMPONENT_C_FILES+=appengrpc/server/swdownloadserver.c
COMPONENT_C_FILES+=appengrpc/server/blockedserver.c

ifeq ($(strip $(FEATURE_SECTION_FILTER_SUPPORT)), used)
COMPONENT_C_FILES+=appengrpc/server/sectionfilterserver.c
endif

ifeq ($(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)), used)
COMPONENT_C_FILES+=appengrpc/server/appurcmserver.c
endif

ifeq ($(DROID), on)
COMPONENT_C_FILES+=appengrpc/server/droidqtestserver.c
endif

else

ifneq ($(filter $(EVOLUTION_PROCESS_TYPE),BROWSER_PROCESS QT_PROCESS CMAF_PROCESS NETFLIX_PROCESS COBALT_PROCESS),)
COMPONENT_C_FILES+=appengrpc/client/appengclientstubs.c
COMPONENT_C_FILES+=appengrpc/client/appbaseclient.c
COMPONENT_C_FILES+=appengrpc/client/appengrpcclient.c
COMPONENT_C_FILES+=appengrpc/client/applistener.c
ifeq ($(strip $(FEATURE_CMAF_2_0)), used)
ifeq ($(strip $(FEATURE_AUTO_STANDBY)), used)
COMPONENT_C_FILES+=appengrpc/client/autostandbyclient.c
endif /* FEATURE_AUTO_STANDBY */
endif /* FEATURE_CMAF_2_0 */
COMPONENT_C_FILES+=appengrpc/client/pmmclient.c
COMPONENT_C_FILES+=appengrpc/client/dvbeimclient.c
COMPONENT_C_FILES+=appengrpc/client/dvbsimclient.c
COMPONENT_C_FILES+=appengrpc/client/hidefclient.c
COMPONENT_C_FILES+=appengrpc/client/networksearchclient.c
COMPONENT_C_FILES+=appengrpc/client/storageclient.c
COMPONENT_C_FILES+=appengrpc/client/streamstateclient.c
COMPONENT_C_FILES+=appengrpc/client/systemclient.c
COMPONENT_C_FILES+=appengrpc/client/transportstreamclient.c
COMPONENT_C_FILES+=appengrpc/client/videoguardclient.c
COMPONENT_C_FILES+=appengrpc/client/diagnosticsclient.c
COMPONENT_C_FILES+=appengrpc/client/contextclient.c
COMPONENT_C_FILES+=appengrpc/client/onsimclient.c
COMPONENT_C_FILES+=appengrpc/client/ofsclient.c
COMPONENT_C_FILES+=appengrpc/client/streamclient.c

ifeq ($(strip $(FEATURE_WIFI_USB_CLIENT_SUPPORT)), used)
COMPONENT_C_FILES+=appengrpc/client/wificlient.c
endif

ifeq ($(strip $(FEATURE_WIFI_CLIENT_SUPPORT)), used)
COMPONENT_C_FILES+=appengrpc/client/wificlient.c
endif

ifeq ($(strip $(FEATURE_CHINESE_INPUT_METHOD)), used)
COMPONENT_C_FILES+=appengrpc/client/pinyinclient.c
endif

ifeq (used, $(strip $(ENGINE_ENABLE_MEDIAPLAYER_SUPPORT)))
COMPONENT_C_FILES+=appengrpc/client/mediaplayerclient.c
endif

ifeq (used, $(strip $(FEATURE_PRE_INTEGRATED_OTT_APPS)))
COMPONENT_C_FILES+=appengrpc/client/preintottappclient.c
endif

ifeq (used, $(strip $(FEATURE_EPG_ADS)))
COMPONENT_C_FILES+=appengrpc/client/epgadsclient.c
endif

COMPONENT_C_FILES+=appengrpc/client/appvodclient.c
COMPONENT_C_FILES+=appengrpc/client/ipclient.c
COMPONENT_C_FILES+=appengrpc/client/frontpanelclient.c
COMPONENT_C_FILES+=appengrpc/client/xtveimclient.c
COMPONENT_C_FILES+=appengrpc/client/xtvsimclient.c
COMPONENT_C_FILES+=appengrpc/client/xtvrcmclient.c
COMPONENT_C_FILES+=appengrpc/client/bmailclient.c
COMPONENT_C_FILES+=appengrpc/client/pinmanclient.c
COMPONENT_C_FILES+=appengrpc/client/playerclient.c
COMPONENT_C_FILES+=appengrpc/client/swdownloadclient.c
ifeq ($(FEATURE_NETFLIX_APP), used)
COMPONENT_C_FILES+=appengrpc/client/netflix_vgcdrmclient.c
endif
ifeq ($(strip $(FEATURE_SECTION_FILTER_SUPPORT)), used)
COMPONENT_C_FILES+=appengrpc/client/sectionfilterclient.c
endif

ifeq ($(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)), used)
COMPONENT_C_FILES+=appengrpc/client/appurcmclient.c
endif

ifeq ($(DROID), on)
COMPONENT_C_FILES+=appengrpc/client/droidqtestclient.c
endif

COMPONENT_C_FILES+=appengrpc/client/blockedclient.c
##########Added for testing API#############
#COMPONENT_C_FILES+=appengrpc/client/testtask.c
endif
endif

###################
# End of Makefile #
###################

