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
#  SOURCE_LOCATION      Source root directory
#
##############################################################################

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/appbase/natlocator.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/appbase/nattime.c
#natutil.c is moved to VMEngine - native/code
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/appbase/natdvbstringutil.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/appbase/engineutil.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/diagnostics/natdiagnostics.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/ffs/natffs.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/persistentstore/natpersistentstore.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/playercontext/natplayercontext.c
ifeq ($(FEATURE_GIRGIT_1_0),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/ResPool/natrespool.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/si/natsi.c

ifeq ($(strip $(FEATURE_MULTI_OFFER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/si/natoffer.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/stream/natstream.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/search/natsearch.c
ifeq ($(FEATURE_OPTIMIZED_SERVICE_LIST),  used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/servicequery/natservicequery.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/natsystem.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/nattransportstream.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/natxtvcontrol.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/natnvram.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/natdata2ird.c

ifeq ($(FEATURE_HOUSEKEEPING), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/housekeeping/nathousekeeping.c
endif

ifeq ($(FEATURE_HDSUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/hd/nathd.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/pin/natpinman.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/remoteaction/natremoteaction.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/user/natblocked.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/user/natfavourites.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/user/natothernetwork.c

ifeq ($(FEATURE_AUTO_FAVOURITES), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/user/natautofavourites.c
endif

ifeq ($(FEATURE_BMAIL), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/videoguard/natbmail.c
endif

ifeq ($(FEATURE_CAM), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/videoguard/natcam.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/videoguard/natpurchase.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/videoguard/natvideoguard.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/videoguard/natbiss.c


COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/xtvsi/natxtvsi.c

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/girgit/natgirgit.c

ifeq ($(FEATURE_IP_PDL), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/session/natsession.c
endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/appbase/natepgutil.c

## If the feature_animagik is not defined, animv2stubs has to added
## animv2stubs should not be included if the animagik version is 2
ifeq ($(strip $(FEATURE_ANIMAGIK_VERSION)), 3)
ifneq ($(strip $(FEATURE_STANDARD_JNI)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/graphics/animv2Stubs.c
endif
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/graphics/natanimation.c
endif


ifeq ($(FEATURE_GLOBAL_SEARCH), used)

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/globalsearch/dp_natglobalsearch.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/globalsearch/natglobalsearch.c
endif

endif

ifeq ($(FEATURE_RICH_METADATA), used)
ifeq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/metadata/natextmetadata.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/metadata/natmdm.c
endif
endif

ifeq ($(FEATURE_METADATA_IMAGE_CACHING), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/metadata/natimgcaching.c
endif

ifeq ($(FEATURE_GPRS_PROXIMITY), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/gprs/natgprs.c
endif

ifeq ($(APP), droid)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/droid/natdroid.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/droid/nateventselfpost.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/droid/natmemtracer.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/droid/natnativeunittest.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/droid/natdroidconfig.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/droid/natmetadata.c
endif

ifeq ($(strip $(FEATURE_XMLDOM_PARSER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/xmlparser/dom/xmldom.c
endif

ifeq ($(strip $(FEATURE_EPG_ADS)), used)
ifneq ($(strip $(FEATURE_STANDARD_JNI)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/epgads/natepgads.c
endif
endif

ifeq ($(strip $(FEATURE_GIRGIT_MANAGER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/girgitmanager/natgirgitmanager.c
endif

ifeq ($(strip $(FEATURE_RESOURCE_POOL)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/resourcepool/natresourcepool.c
endif

ifeq ($(strip $(FEATURE_PROFILING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/profile/natprofile.c
endif

ifeq ($(strip $(FEATURE_PVR_FOLDER_SUPPORT)),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/content/natfolder.c
endif

ifeq ($(strip $(FEATURE_CONTENT_USER_RATING)),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/user/upm/natupm.c
endif
ifeq ($(strip $(FEATURE_NPVR_SUPPORT)),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/user/upm/natupm.c
endif
ifeq ($(strip $(FEATURE_VOD_CATALOGUE_ID_FROM_UPM_SUPPORT)),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/user/upm/natupm.c
endif
ifeq ($(strip $(FEATURE_ENABLE_ABR_SESSION_MANAGEMENT)),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/user/upm/natupm.c
endif

ifeq ($(strip $(FEATURE_UNIFIED_PLANNER_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/ppm/natppm.c
ifeq (used, $(strip $(FEATURE_UNIFIED_CONFLICT_HANDLING)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/rcm/naturcm.c
endif
endif

ifeq ($(strip $(FEATURE_XDEBUG_RUNTIME_CONFIGURATION_SUPPORT)),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/xdebug/natfeaturexdebug.c
endif


ifeq ($(FEATURE_GENIE_SUPPORT), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/geniesupport/natgeniesupport.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/droidFileOpr/natdroidfileopr.c
endif

ifeq ($(PA), on)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/performance/natPerformanceAnalysis.c
endif

ifeq (used, $(strip $(FEATURE_MEDIA_GATEWAY_CLIENT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/gateway/natgateway.c
endif

ifeq (used, $(strip $(FEATURE_CONTENT_PREDICTION)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/prediction/natprediction.c
endif

ifeq ($(strip $(FEATURE_SYSTEM_HISTORY)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/syshistory/natsyshistory.c
endif

ifeq ($(strip $(FEATURE_REMOTE_QUICKSET)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/rcuconfig/natrcuconfig.c
endif

ifeq ($(strip $(FEATURE_ONEWAY_RECOMMENDATIONS)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/recommendations/natrecommendations.c
endif

ifeq ($(strip $(FEATURE_SYSTEM_HEALTH_REPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/report/natgenericsysreport.c
endif

ifeq (used, $(strip $(FEATURE_TEVEL_SENSOR_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/system/dda/natddadata.c
endif

ifeq ($(strip $(FEATURE_HDMI_CEC_SUPPORT)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/com/nds/epg/hdmicec/nathdmicec.c
endif

###################
# End of Makefile #
###################

