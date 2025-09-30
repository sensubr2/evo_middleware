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
#This file has the implementation of the common functions used by all the containers
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_plugin_common_utils.c
#EPG Container
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/epgcont_cbs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/epgcont_plugin.c

#Tuner Container
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_tuner_plugin.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_tuner_plugin_cbs.c

#UMS_DM This is common for all the containers
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_vactions.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_init_handler.c

#Enable PVR plugin and SRS plugin only for PVR boxes by checking the box type
ifeq ($(BOX_TYPE), xtv)
ifeq ($(FEATURE_EMD_SUPPORT),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_planner_plugin_dp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_planner_plugin_cbs_dp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_srs_dm_dp.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_srs_dm_cat_cbs_dp.c
else
#PVR plugin
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_planner_plugin.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_planner_plugin_cbs.c
#SRS plugin
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_srs_dm_cat_cbs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_srs_dm_pcdb_cbs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_srs_dm.c
#Removing below file as registering for PCDB ready callback is no longer required.
#COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_db_util.c
endif

COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_srs_dm_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_srs_dm_bm_cbs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_srs_dm_vendor_cbs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_srs_dm_cbs_common.c

endif
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_root_cont.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_root_cont_cbs.c

ifeq ($(FEATURE_HN_PLUGIN_SUPPORT),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_hn_cont_cbs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_hn_items.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_hn_items_cb.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_hn.c
endif

ifeq ($(FEATURE_SYNC_AND_GO),used)
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_tfm_dm_plugin.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_tfm_dm_plugin_cbs.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_tfm_dm_plugin_common.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_tfm_dm_plugin_api.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_tfm_dm_plugin_pcdb.c
COMPONENT_C_FILES+=$(SOURCE_OFFSET)/ums_dm_cds_opt_actions.c
endif
###################
# End of Makefile #
###################
