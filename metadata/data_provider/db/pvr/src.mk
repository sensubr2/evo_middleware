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
#  Author       :
#  Type of file :  makefile
#  Project      :
#  Description  :  Script to define C source files for compiling PVR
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

COMPONENT_C_FILES:=src/pvr_init.c
COMPONENT_C_FILES+=src/pvr_db.c
COMPONENT_C_FILES+=src/pvr_schema.c
COMPONENT_C_FILES+=src/pvr_access.c
COMPONENT_C_FILES+=src/pvr_util.c
COMPONENT_C_FILES+=src/dp_db_util.c
COMPONENT_C_FILES+=src/pvr_prepared_query.c

ifeq ($(FEATURE_SERIES_LINK),used)
COMPONENT_C_FILES+=src/signup_db.c
COMPONENT_C_FILES+=src/pvrxsignup.c
endif

ifeq ($(FEATURE_VOD_DLD_SUPPORT),used)
COMPONENT_C_FILES+=src/deleted_table_query.c
endif

ifeq (used, $(strip $(FEATURE_SYNC_AND_GO)))
COMPONENT_C_FILES+=src/transcode_prepared_query.c
COMPONENT_C_FILES+=src/transcode_query.c
endif
ifeq ($(strip $(FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM)), used)
COMPONENT_C_FILES+=src/pvr_task.c
COMPONENT_C_FILES+=src/pvr_query.c
endif

ifeq ($(BOX_TYPE), zapper)
COMPONENT_C_FILES+=src/pvrnvsyn.c
COMPONENT_C_FILES+=src/pvrnvctlg.c
else
ifeq (used, $(strip $(FEATURE_USB_XTVLITE)))
#zapper
COMPONENT_C_FILES+=src/pvrnvsyn.c
COMPONENT_C_FILES+=src/pvrnvctlg.c
#xtv
COMPONENT_C_FILES+=src/pvr_xtvutil.c
COMPONENT_C_FILES+=src/signup_util.c
COMPONENT_C_FILES+=src/signup_xtvutil.c
else
ifeq ($(strip $(BOX_TYPE)), xtv)
COMPONENT_C_FILES+=src/pvr_xtvutil.c
COMPONENT_C_FILES+=src/signup_util.c
COMPONENT_C_FILES+=src/signup_xtvutil.c
endif
endif
endif

ifeq (used, $(strip $(FEATURE_USB_XTVLITE)))
ifeq (used, $(strip $(FEATURE_BOOKED_PROGRAMS_IN_NVRAM)))
COMPONENT_C_FILES+=src/dvrctlg.c
endif
endif

ifeq ($(BOX_TYPE), xtv)
COMPONENT_C_FILES+=src/pvrxctlg.c
endif

ifeq ($(FEATURE_NPVR_SUPPORT), used)
COMPONENT_C_FILES+=src/cdvr_cache.c
COMPONENT_C_FILES+=src/pvr_parse_catalog_item_util.c
COMPONENT_C_FILES+=src/json_parse_catalogitem.c
ifneq ($(strip $(FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM)), used)
COMPONENT_C_FILES+=src/pvr_task.c
endif
ifeq ($(FEATURE_NOTIFICATION_SERVICES_SUPPORT), used)
COMPONENT_C_FILES+=src/cdvr_notification_hdl_tb.c
endif
endif


ifeq ($(FEATURE_IMAGE_CACHING_OF_BOOKED_PROGRAM), used)
ifeq ($(FEATURE_VOD_DLD_SUPPORT), used)
COMPONENT_C_FILES+=src/pvr_vod_poster_dld.c
endif
endif

###################
# End of Makefile #
###################

