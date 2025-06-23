#############################################################################
#  Copyright (c) 2013  : NDS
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
#  Description  :  Script to define C source files for compiling lps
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

LOCAL_MSG:= "************LocalPlannerServices files*************"
    $(call WARNING, LOCAL_MSG)

COMPONENT_C_FILES+=$(SOURCE_OFFSET)lps_version.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_series.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_util.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_xclient.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_xpush.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_xsetup.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_corestubs.c

ifeq (used, $(strip $(FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_cse.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_service.c

ifeq (used, $(strip $(FEATURE_EMD_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_emd_pgin.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_dvbeim_new.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_sdbm_pgin.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_dvbeim.c
endif


ifeq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_dp_book.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_dp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_dp_xctlgser.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_dpadapter.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_dp_list.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_dp_list_legacy.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_dp_filters.c
else
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_xctlgser.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_book.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_list.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_event.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_init.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_rcm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_signup.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_manrec.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_config.c

ifeq ($(strip $(FEATURE_UPNP_MEDIASERVER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/RemoteBooking/lps_remotesrsaction.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/RemoteBooking/lps_remotecdsaction.c
endif

ifeq ($(strip $(FEATURE_SYNC_AND_GO)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/RemoteBooking/lps_remotetransformaction.c
endif

ifeq ($(strip $(FEATURE_REMOTE_BOOKING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/RemoteBooking/lps_remotebook.c
endif

ifeq ($(strip $(FEATURE_REMOTE_BOOKING)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/RemoteBooking/remotebookhelper.c
else
ifeq ($(strip $(FEATURE_UPNP_MEDIASERVER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/RemoteBooking/remotebookhelper.c
endif
endif

ifeq (used, $(strip $(FEATURE_PVR_FOLDER_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_tag.c
endif

#############################################################################
#    For Utilities
#############################################################################


#############################################################################
#   Box Type Zapper and FEATURE_USB_XTVLITE are mutually exclusive and
#   pscadapter.c is required in both cases
#############################################################################
ifeq ($(BOX_TYPE), zapper)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_pscadapter.c
else
ifeq (used, $(strip $(FEATURE_USB_XTVLITE)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvr_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvr_ctlg.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvr_rcm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvr_setup.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvrwrapper.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_pscadapter.c
ifeq (used, $(strip $(FEATURE_PVR_FOLDER_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvr_tag.c
endif
endif
endif

ifeq ($(strip $(FEATURE_DAI_ZAPPER)), used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvr_client.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvr_ctlg.c 
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvr_rcm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvr_setup.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvrwrapper.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/lps_pscadapter.c
ifeq (used, $(strip $(FEATURE_PVR_FOLDER_SUPPORT)))
COMPONENT_C_FILES+=$(SOURCE_OFFSET)src/code/dvrlitewrap/code/dvr_tag.c
endif
endif

#############################################################################
# End of Makefile
#############################################################################

