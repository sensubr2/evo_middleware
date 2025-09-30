#############################################################################
#  Copyright(c) 2021  : Synamedia Limited
#
#  P R O P R I E T A R Y    &    C O N F I D E N T I A L
#
#  The copyright of this document is vested in Synamedia Limited without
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

ifeq (used, $(strip $(FEATURE_VWS_SUPPORT)))
COMPONENT_C_FILES+=json/src/vso_api/dpa_json_cmdc_content.c
COMPONENT_C_FILES+=json/src/dpa_json.c
COMPONENT_C_FILES+=json/src/vso_api/dpa_json_cmdc_common.c
COMPONENT_C_FILES+=json/src/vso_api/dpa_json_cmdc_resp.c
COMPONENT_C_FILES+=json/src/vso_api/dpa_json_cmdc_req.c
COMPONENT_C_FILES+=json/src/vso_api/dpa_json_cmdc_service.c
COMPONENT_C_FILES+=json/src/vso_api/dpa_json_cmdc_recommend_req.c
COMPONENT_C_FILES+=json/src/vso_api/dpa_json_db.c
COMPONENT_C_FILES+=json/src/dpa_json_usb_content_listing_resp.c

## As part of Evo12(PPM) GW booking user story, vws enabled
## but below file implementaion mandated with PPVR which not required for above story
ifeq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_C_FILES+=json/src/vso_api/dpa_json_pps_req.c
endif

COMPONENT_C_FILES+=json/src/vso_api/dpa_json_pps_resp.c
COMPONENT_C_FILES+=json/src/dpa_json_util.c
COMPONENT_C_FILES+=json/src/vso_api/dpa_json_upm_req.c
COMPONENT_C_FILES+=json/src/vso_api/dpa_json_upm_resp.c

endif

ifeq (used, $(strip $(FEATURE_INFINITE_UX_SUPPORT)))
COMPONENT_C_FILES+=json/src/middleware_api/src/dpa_json_mw_booking_info.c
COMPONENT_C_FILES+=json/src/middleware_api/src/dpa_json_mw_bookings_info_list.c
ifeq (used, $(strip $(FEATURE_IBSI_SUPPORT)))
COMPONENT_C_FILES+=json/src/middleware_api/src/dpa_json_mw_channels.c
COMPONENT_C_FILES+=json/src/middleware_api/src/dpa_json_mw_events.c
endif
COMPONENT_C_FILES+=json/src/middleware_api/src/dpa_json_mw_connected_blocked.c
endif

ifeq ($(FEATURE_REF_API_SUPPORT),used)
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_lib_req.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_lib_resp.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_util.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_channels_req.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_channels_resp.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_user_profiles_req.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_user_profiles_resp.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_content_instances_req.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_content_instances_resp.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_db.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_categories_req.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_categories_resp.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_grid_req.c

ifeq (used, $(strip $(FEATURE_ENHANCED_PLANNER_SEARCH)))
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_lib_enhanced_search_req.c
endif

ifeq (used, $(strip $(FEATURE_IBSI_SUPPORT)))
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_grid_resp.c

## below file shoudn't compile for C-unit testing, because mock file has been added for C-unit test cases
ifneq ($(BUILD_UNIT_TEST),yes)
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_ibsi_qc.c
endif

    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_ibsi_qc_task.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_content_req.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_content_resp.c
else
    ifeq (used, $(strip $(FEATURE_MHSI_SUPPORT)))
        COMPONENT_C_FILES+=json/src/ref_api/src/mhsi/dpa_json_ref_mhsi_grid_resp.c
    else
        COMPONENT_C_FILES+=json/src/ref_api/src/dvbsi/dpa_json_ref_dvbsi_grid_resp.c
    endif
endif
ifeq (used, $(strip $(FEATURE_EPG_ADS)))
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_ads_req.c
    COMPONENT_C_FILES+=json/src/ref_api/src/dpa_json_ref_ads_resp.c
endif
endif

ifeq ($(FEATURE_RCE_SUPPORT),used)
    COMPONENT_C_FILES+=native/bookmark/src/bookmark_pkn.c
endif

COMPONENT_C_FILES+=common/pkr_init.c
COMPONENT_C_FILES+=common/pkr_task.c
COMPONENT_C_FILES+=common/pkr_db.c
COMPONENT_C_FILES+=native/src/pkn_init.c


ifeq ($(FEATURE_EMD_SUPPORT), used)
    COMPONENT_C_FILES+=common/event/dpp_event_api.c
    COMPONENT_C_FILES+=common/service/dpp_service_api.c
    COMPONENT_C_FILES+=common/pvr/dpp_pvr_api.c
    COMPONENT_C_FILES+=native/src/pkn_query.c
    COMPONENT_C_FILES+=native/service/src/dp_servicequery.c
    COMPONENT_C_FILES+=native/service/src/service_query.c
    COMPONENT_C_FILES+=native/service/src/favorite_query.c
    COMPONENT_C_FILES+=native/service/src/blocked_query.c
    COMPONENT_C_FILES+=native/service/src/dbutil.c
    COMPONENT_C_FILES+=native/service/src/dp_dvbsim.c
    COMPONENT_C_FILES+=native/service/src/dp_favourites.c
    COMPONENT_C_FILES+=native/service/src/dp_blocked.c
    COMPONENT_C_FILES+=native/service/src/dp_onsim.c
    COMPONENT_C_FILES+=native/service/src/dp_profile.c
    COMPONENT_C_FILES+=native/service/src/dbsadapter.c
    COMPONENT_C_FILES+=native/search/src/dp_searchresults.c
    COMPONENT_C_FILES+=native/search/src/dp_globalsearch.c
    COMPONENT_C_FILES+=native/search/src/dp_acresults.c

    COMPONENT_C_FILES+=native/event/src/eitsc_nq.c
    ifeq ($(FEATURE_VOD_PHASE3), used)
        COMPONENT_C_FILES+=native/rmd/src/dp_mdm_enc.c
        COMPONENT_C_FILES+=native/vod/src/dputil.c
        COMPONENT_C_FILES+=native/vod/src/dp_vod_db.c
    endif

    ifeq (used, $(strip $(FEATURE_MHSI_SUPPORT)))
        COMPONENT_C_FILES+=native/event/src/ibsi_dvbeim.c
    else
        COMPONENT_C_FILES+=native/event/src/dp_dvbeim.c
    endif

    ifneq ($(FEATURE_IBSI_SUPPORT),used)
        COMPONENT_C_FILES+=native/event/src/sems.c
    endif
else
    ifeq ($(FEATURE_VOD_PHASE3), used)
        COMPONENT_C_FILES+=native/vod/src/dpmdm.c
        COMPONENT_C_FILES+=native/vod/src/dpglobalsearch.c
        COMPONENT_C_FILES+=native/vod/src/dp_sql.c
        COMPONENT_C_FILES+=native/vod/src/dputil.c
        COMPONENT_C_FILES+=native/vod/src/dp_vod_db.c
    endif
endif

ifeq (used, $(strip $(FEATURE_PPVR_SUPPORT)))
COMPONENT_C_FILES+=native/pvr/src/pvrqueryutil.c
COMPONENT_C_FILES+=native/pvr/src/pvrquery.c
COMPONENT_C_FILES+=native/pvr/src/pvrclient.c

ifeq ($(strip $(FEATURE_RICH_METADATA)), used)
COMPONENT_C_FILES+=native/rmd/src/dp_mdm.c
COMPONENT_C_FILES+=native/rmd/agents/pvr/src/dp_packer_mdm.c
COMPONENT_C_FILES+=native/rmd/agents/pvr/src/rmd_mda_pvr.c
COMPONENT_C_FILES+=native/rmd/src/rmd_mda_interface.c

ifeq ($(FEATURE_IP_CMDC_CLIENT),used)
COMPONENT_C_FILES+=native/rmd/agents/cmdc/src/rmd_mda_cmdc.c
COMPONENT_C_FILES+=native/rmd/agents/cmdc/src/rmd_cmdc_content_delivery.c
else
COMPONENT_C_FILES+=native/rmd/stubs/stubs_rmd_mda_cmdc.c
endif

ifeq ($(FEATURE_NPVR_SUPPORT),used)
COMPONENT_C_FILES+=native/rmd/agents/ppsc/src/rmd_mda_ppsc.c
else
COMPONENT_C_FILES+=native/rmd/stubs/stubs_rmd_mda_ppsc.c
endif

else
COMPONENT_C_FILES+=native/rmd/stubs/stubs_rmd_mda_pvr.c
endif

ifeq ($(strip $(FEATURE_MR_DVR_CLIENT)), used)
COMPONENT_C_FILES+=native/search/src/dp_dataretreiver.c
else
ifeq ($(strip $(FEATURE_DRM_ABR_VOD)), used)
COMPONENT_C_FILES+=native/search/src/dp_dataretreiver.c
else
ifeq ($(strip $(FEATURE_RICH_METADATA_STORAGE_IN_DISK)), used)
COMPONENT_C_FILES+=native/search/src/dp_dataretreiver.c
else
ifeq ($(strip $(FEATURE_HEP_BILL_ON_VIEW)), used)
COMPONENT_C_FILES+=native/search/src/dp_dataretreiver.c
else
ifeq ($(strip $(FEATURE_GROUP_PROP_IN_HDD)), used)
COMPONENT_C_FILES+=native/search/src/dp_dataretreiver.c
endif
endif
endif
endif
endif

ifeq ($(BOX_TYPE), xtv)
COMPONENT_C_FILES+=native/pvr/src/signupquery.c
endif

endif


###################
# End of Makefile #
###################

